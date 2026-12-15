/**
 * Script to extract the Rival Realms images from "IMAGES.DAT".
 *
 * The images are not stored as data; instead the rendering routines are stored directly as assembly code.
 * We execute this code using a simple x86 emulator, which is more portable than trying to run the assembly directly
 * (albeit a tad slower).
 *
 * Thanks to Reddit user 0xa0000 for this solution.
 *
 * ---
 *
 * TEAM COLOR MASKS:
 *
 * Each image's rendering routine is given a pointer (in ESI) to an array of 6 "team colors". When the original game
 * draws a unit, it passes the 6 palette indices for the unit's team - or, if the unit is flashing because it is
 * selected or resting, a different set of 6 colors. Every pixel is therefore either:
 *
 *  - a TEAM COLOR pixel, whose value was read from the team color array, or
 *  - a FIXED pixel, whose value is hard-coded in the routine (as an immediate operand).
 *
 * We render every image using player 1's team colors (160-165). Unfortunately, some routines ALSO write fixed pixels
 * using those same indices (for example, the dark red details on the Light Cavalry's horse), so the extracted image
 * alone cannot tell us which pixels should change color.
 *
 * To solve this, the emulator keeps track of where every byte in its registers came from. Alongside each register, it
 * stores a "tag" for each of the register's 4 bytes:
 *
 *  - 0 means the byte did not come from the team color array.
 *  - N (1-6) means the byte was copied from team color N-1 (i.e. from [ESI + N-1]).
 *
 * Tags follow the data as it is moved around (mov, xchg), and are written out alongside the pixels (stos). The result
 * is a "mask" image for each image, where every team color pixel holds its team color offset (0-5) and every other
 * pixel holds `noTeamColor`. At runtime, the mask tells the shader which pixels to recolor.
 */

#include "image-extractor.h"

#include <cassert>
#include <cstdint>  // std::uint8_t
#include <iostream>
#include <stdexcept>  // std::runtime_error

#include "gfx/Image.h"
#include "gfx/Palette.h"
#include "utils/FileUtils.h"
#include "utils/MathUtils.h"

#include "setup-utils.h"

namespace Rival { namespace Setup {

// Largest image in "IMAGES.DAT" is 128 x 128
static constexpr int maxWidth = 128;
static constexpr int maxHeight = 128;

// Size of pixel data, in bytes
static constexpr int imageSize = maxWidth * maxHeight;

// 4 byte header: number of images in file
static constexpr int headerSize = 4;

// Team colors to use when rendering
// (these 6 colors correspond to a single team)
const constexpr int numTeamColors = 6;
static const std::uint8_t teamColors[numTeamColors] = { 160, 161, 162, 163, 164, 165 };

// Pixel value corresponding to transparency
static constexpr std::uint8_t transparentColor = 0xff;

// Mask value for pixels that are not team colors.
// This matches the transparent color, so that any padding added around mask images is treated as "not a team color".
static constexpr std::uint8_t noTeamColor = 0xff;

// Register byte tag meaning "this byte did not come from the team color array" (see TEAM COLOR MASKS, above)
static constexpr std::uint8_t untagged = 0;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// x86 Emulation
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum Register
{
    AX,
    CX,
    DX,
    BX,
    SP,
    BP,
    SI,
    DI,
    NREGS
};

enum class OpSize : std::uint8_t
{
    SIZE8 = 1,
    SIZE16 = 2,
    SIZE32 = 4
};

class CpuEmu
{
public:
    // Addresses that we will read/write from/to.
    // The actual values we use here are not important since we know in advance that all writes will be to our image
    // buffer, and all reads will be from our team color array. So, all we really care when we see a read/write
    // operation about is the offset *from* these addresses.
    // We use some recognisable values here, just so that we can verify this assumption.
    static constexpr std::uint32_t image_base = 0x10000000;
    static constexpr std::uint32_t team_color_base = 0x20000000;

    explicit CpuEmu(const std::uint8_t* code, std::size_t code_size)
        : code_ { code }
        , code_size_ { code_size }
    {
    }

    bool done() const
    {
        return pc_ >= code_size_;
    }

    /**
     * Executes the next image's rendering routine.
     *
     * Pixels are written to `image_`, and their team color offsets (or `noTeamColor`) are written to `mask_`.
     */
    void extract_image(
            std::vector<std::uint8_t>& image_, std::vector<std::uint8_t>& mask_, int imageWidth, int imageHeight)
    {
        // Initialize registers to some arbitrary value.
        // This is not strictly necessary but should help catch any bugs that might arise from unexpected behavior
        // (e.g. when porting or trying to use the "emulator" with unsupported code).
        memset(regs_, 0xCC, sizeof(regs_));

        // Initially, no register contains a team color
        memset(tags_, untagged, sizeof(tags_));

        regs_[Register::DX] = imageWidth;       // stride
        regs_[Register::DI] = image_base;       // dest
        regs_[Register::SI] = team_color_base;  // team colors

        for (;;)
        {
            std::uint8_t inst = pc_u8();
            opsize_ = OpSize::SIZE32;
            if (inst == 0x66)
            {
                opsize_ = OpSize::SIZE16;
                inst = pc_u8();
            }

            if (inst == 0x03)
            {
                // add r16/32, r/m16/32
                modrm();
                require_untagged(read_reg_tags(reg_) | read_rm_tags());
                write_reg(reg_, read_reg(reg_) + read_rm());
            }
            else if ((inst & 0xf0) == 0x40)
            {
                // inc/dec r16/32
                const int r = inst & 7;
                require_untagged(read_reg_tags(r));
                write_reg(r, read_reg(r) + (inst & 8 ? -1 : 1));
            }
            else if (inst == 0x69)
            {
                // imul r16/32, r/m16/32, imm16/32
                modrm();
                require_untagged(read_rm_tags());
                write_reg(reg_, read_rm() * imm());
            }
            else if (inst == 0x6b)
            {
                // imul r16/32, r/m16/32, imm8
                modrm();
                require_untagged(read_rm_tags());
                write_reg(reg_, read_rm() * imm8());
            }
            else if (inst == 0x83)
            {
                // aluop r/m16/32, imm8
                modrm();
                if (reg_ != 0)
                    halt();
                require_untagged(read_rm_tags());
                write_rm(read_rm() + imm8());
            }
            else if (inst == 0x8a)
            {
                // mov r8, r/m8
                // This is how a single team color is typically loaded, e.g. `mov al, [esi+2]`.
                modrm();
                opsize_ = OpSize::SIZE8;
                const std::uint32_t tags = read_rm_tags();
                write_reg(reg_, read_rm());
                write_reg_tags(reg_, tags);
            }
            else if (inst == 0x86)
            {
                // xchg r8, r/m8
                // Tags are swapped along with the values.
                modrm();
                opsize_ = OpSize::SIZE8;
                auto tmp = read_reg(reg_);
                auto tmpTags = read_reg_tags(reg_);
                const std::uint32_t rmTags = read_rm_tags();
                write_reg(reg_, read_rm());
                write_reg_tags(reg_, rmTags);
                write_rm(tmp);
                write_reg_tags(rm_, tmpTags);
            }
            else if (inst == 0x8b)
            {
                // mov r16/32, r/m16/32
                // This can load several team colors at once, e.g. `mov eax, [esi]`.
                modrm();
                const std::uint32_t tags = read_rm_tags();
                write_reg(reg_, read_rm());
                write_reg_tags(reg_, tags);
            }
            else if (inst == 0xaa)
            {
                // stosb
                opsize_ = OpSize::SIZE8;
                stos(image_, mask_, imageWidth * imageHeight);
            }
            else if (inst == 0xab)
            {
                // stosw/stosd
                stos(image_, mask_, imageWidth * imageHeight);
            }
            else if ((inst & 0xf0) == 0xb0)
            {
                // mov reg, imm
                // This is how fixed pixel values are loaded; write_reg clears any tags.
                if (!(inst & 8))
                    opsize_ = OpSize::SIZE8;
                write_reg(inst & 7, imm());
            }
            else if (inst == 0xc3)
            {
                // ret
                break;
            }
            else
            {
                halt();
            }
        }
    }

private:
    std::uint32_t regs_[Register::NREGS] = {};

    // Shadow copy of `regs_`, holding a tag for each register byte (see TEAM COLOR MASKS, above).
    // For example, after `mov ax, [esi+2]`, `tags_[AX]` will be 0x????0403:
    // AL came from team color 2 (tag 3), and AH came from team color 3 (tag 4).
    std::uint32_t tags_[Register::NREGS] = {};
    std::uint32_t pc_ = 0;
    const std::uint8_t* code_;
    std::size_t code_size_;
    OpSize opsize_ = OpSize::SIZE32;
    // modrm
    std::uint8_t mod_ {}, reg_ {}, rm_ {};
    std::uint32_t addr_ {};

    [[noreturn]] void halt()
    {
        throw std::runtime_error { "Fatal error, halting" };
    }

    // Handles all writes to the image.
    // Each byte of AX becomes a pixel, and the tag for that byte becomes the corresponding pixel of the mask.
    void stos(std::vector<std::uint8_t>& image_, std::vector<std::uint8_t>& mask_, int size)
    {
        auto& edi = regs_[Register::DI];
        std::uint32_t sz = (std::uint32_t) opsize_;
        if (edi < image_base || edi + sz > image_base + size)
        {
            halt();
        }
        auto val = regs_[Register::AX];
        auto tags = tags_[Register::AX];
        while (sz--)
        {
            const std::uint8_t tag = tags & 0xff;
            mask_[edi - image_base] = (tag == untagged) ? noTeamColor : tag - 1;
            image_[edi++ - image_base] = (std::uint8_t) val;
            val >>= 8;
            tags >>= 8;
        }
    }

    // Reads the bytes of a register (from `regs_` or `tags_`), according to the current operand size.
    // Values are not sign-extended.
    std::uint32_t read_register_bytes(const std::uint32_t* registers, int r) const
    {
        assert(r >= 0 && r < Register::NREGS);
        if (opsize_ == OpSize::SIZE8)
        {
            // 8-bit registers 4-7 are AH, CH, DH, BH (the second byte of AX, CX, DX, BX)
            if (r & 4)
            {
                return (registers[r & 3] >> 8) & 0xff;
            }
            else
            {
                return registers[r & 3] & 0xff;
            }
        }
        else if (opsize_ == OpSize::SIZE16)
        {
            return registers[r] & 0xffff;
        }
        else
        {
            return registers[r];
        }
    }

    // Writes the bytes of a register (in `regs_` or `tags_`), according to the current operand size.
    // Bytes outside the operand size are left untouched.
    void write_register_bytes(std::uint32_t* registers, int r, std::uint32_t val)
    {
        assert(r >= 0 && r < Register::NREGS);
        if (opsize_ == OpSize::SIZE8)
        {
            if (r & 4)
            {
                registers[r & 3] = (registers[r & 3] & 0xffff00ff) | ((val & 0xff) << 8);
            }
            else
            {
                registers[r] = (registers[r] & 0xffffff00) | (val & 0xff);
            }
        }
        else if (opsize_ == OpSize::SIZE16)
        {
            registers[r] = (registers[r] & 0xffff0000) | (val & 0xffff);
        }
        else
        {
            registers[r] = val;
        }
    }

    int32_t read_reg(int r)
    {
        const std::uint32_t val = read_register_bytes(regs_, r);
        if (opsize_ == OpSize::SIZE8)
        {
            return (int8_t) val;
        }
        else if (opsize_ == OpSize::SIZE16)
        {
            return (int16_t) val;
        }
        return val;
    }

    std::uint32_t read_reg_tags(int r) const
    {
        return read_register_bytes(tags_, r);
    }

    void write_reg_tags(int r, std::uint32_t tags)
    {
        write_register_bytes(tags_, r, tags);
    }

    // Gets the tags for the r/m operand decoded by `modrm`.
    // For a register, these are the register's tags; for memory (which is always the team color array), each byte is
    // tagged with its own position in the array.
    std::uint32_t read_rm_tags() const
    {
        if (mod_ == 0b11)
        {
            return read_reg_tags(rm_);
        }

        const std::uint32_t sz = (std::uint32_t) opsize_;
        const std::uint32_t ofs = addr_ - team_color_base;  // read_rm has already validated this address
        std::uint32_t res = 0;
        for (std::uint32_t i = 0; i < sz; ++i)
        {
            res |= (ofs + i + 1) << (8 * i);
        }
        return res;
    }

    // Arithmetic is only ever used to calculate addresses, never to modify team colors.
    // If that assumption is ever broken, we have no way of knowing what the result means, so we stop.
    void require_untagged(std::uint32_t tags)
    {
        if (tags != 0)
        {
            halt();
        }
    }

    // Handles all reads of team colors
    int32_t read_rm()
    {
        if (mod_ == 0b11)
        {
            return read_reg(rm_);
        }

        const std::uint32_t sz = (std::uint32_t) opsize_;
        if (addr_ < team_color_base || addr_ + sz > team_color_base + numTeamColors)
        {
            halt();
        }

        auto ofs = addr_ - team_color_base;

        std::uint32_t res = 0;
        for (std::uint32_t i = 0; i < sz; ++i)
        {
            res |= teamColors[ofs + i] << (8 * i);
        }
        return res;
    }

    // Writes a value to a register.
    // The written bytes lose any tags; callers that copy team colors must restore them using `write_reg_tags`.
    void write_reg(int r, std::uint32_t val)
    {
        write_register_bytes(regs_, r, val);
        write_register_bytes(tags_, r, untagged);
    }

    void write_rm(std::uint32_t val)
    {
        if (mod_ != 0b11)
        {
            halt();
        }
        write_reg(rm_, val);
    }

    int32_t imm8()
    {
        return (int8_t) pc_u8();
    }

    int32_t imm32()
    {
        return (int32_t) pc_u32();
    }

    int32_t imm()
    {
        if (opsize_ == OpSize::SIZE8)
        {
            return imm8();
        }
        else if (opsize_ == OpSize::SIZE16)
        {
            return (int16_t) pc_u16();
        }
        else
        {
            return imm32();
        }
    }

    void modrm()
    {
        const std::uint8_t mrm = pc_u8();

        mod_ = (mrm >> 6) & 0x3;
        reg_ = (mrm >> 3) & 0x7;
        rm_ = (mrm >> 0) & 0x7;

        if (mod_ != 0b11)
        {
            if (rm_ == 0b100)
            {
                halt();
            }
            addr_ = regs_[rm_];
            if (mod_ == 0b01)
            {
                addr_ += imm8();
            }
            else if (mod_ == 0b10)
            {
                addr_ += imm32();
            }
        }
    }

    std::uint8_t pc_u8()
    {
        assert(pc_ < code_size_);
        return code_[pc_++];
    }

    uint16_t pc_u16()
    {
        uint16_t res = pc_u8();
        res |= pc_u8() << 8;
        return res;
    }

    std::uint32_t pc_u32()
    {
        std::uint32_t res = pc_u8();
        res |= pc_u8() << 8;
        res |= pc_u8() << 16;
        res |= pc_u8() << 24;
        return res;
    }
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Image Extraction
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/**
 * Extracts images from the given "IMAGES.DAT" file, to the given output directory.
 */
void extractImages(std::string inputFile, std::string outputDir)
{
    // Read the file
    auto imagesDatFile = FileUtils::readBinaryFile(inputFile);

    // Execute the instructions using our x86 emulator
    std::uint8_t* codeStart = imagesDatFile.data() + headerSize;
    std::size_t codeSize = imagesDatFile.size() - headerSize;
    CpuEmu emu { codeStart, codeSize };

    for (int i = 0; !emu.done(); ++i)
    {
        std::vector<std::uint8_t> imageData(imageSize, transparentColor);
        std::vector<std::uint8_t> maskData(imageSize, noTeamColor);
        emu.extract_image(imageData, maskData, maxWidth, maxHeight);

        // Figure out the image dimensions based on what was drawn
        int w = 0;
        int h = 0;
        for (int y = 0; y < maxHeight; ++y)
        {
            for (int x = 0; x < maxWidth; ++x)
            {
                if (imageData[x + y * maxWidth] != transparentColor)
                {
                    if (x > w)
                    {
                        w = x + 1;
                    }
                    if (y > h)
                    {
                        h = y + 1;
                    }
                }
            }
        }

        // Ensure the image is not empty (should never happen)
        if (w == 0)
        {
            w = 1;
        }
        if (h == 0)
        {
            h = 1;
        }

        // Ensure the image is square
        if (w > h)
        {
            h = w;
        }
        else if (h > w)
        {
            w = h;
        }

        // Round image dimensions to nearest power of 2
        w = h = MathUtils::nextPowerOf2(w);

        // Almost all game images expect to be rendered onto a 64x64px canvas. This is evident from the offset at which
        // they get rendered by `IMAGES.DAT`. However, there are a couple of exceptions which we keep small:
        //   1. Unit hitboxes
        //   2. The "issue command" effect
        const bool isHitbox = i >= 612 && i <= 619;
        const bool isMovementIndicator = i >= 676 && i <= 681;
        if (!isHitbox && !isMovementIndicator && w < 64)
        {
            w = h = 64;
        }

        // Save the rendered image to disk
        std::string filename = outputDir + "\\img_" + zeroPad(i, 4) + ".tga";
        std::cout << "Saving image " << filename << "\n";
        ImageProperties props;
        props.stride = maxWidth;
        Image image = Image::createByMove(w, h, std::move(imageData), props);
        writeImage(image, Palette::paletteGame, filename);

        // Save the team color mask (the palette is irrelevant here, but we need one to write the file)
        std::string maskFilename = outputDir + "\\img_" + zeroPad(i, 4) + "_mask.tga";
        Image mask = Image::createByMove(w, h, std::move(maskData), props);
        writeImage(mask, Palette::paletteGame, maskFilename);
    }
}

}}  // namespace Rival::Setup
