# Texture Builder

A utility program for building textures from individual indexed TGA sprites.

## :wrench: Setup

This application requires a list of definition files, which can be found in the [`dist`](/dist/setup/definitions) folder.

It also requires the source images, which can be extracted using [image-extractor](/projects/image-extractor) and [interface-extractor](/projects/interface-extractor), or by running [setup](/projects/setup).

## :runner: Run

Pass the directory containing the images, followed by a directory of definition files:

```
texture-builder.exe path/to/images path/to/definitions/game
```

To build a single texture, pass a definition file instead of a directory:

```
texture-builder.exe path/to/images path/to/definitions/game/hitbox.def
```

Alternatively, use interactive mode to be prompted for these paths:

```
texture-builder.exe --interactive
```

Textures are saved to a `textures` directory by default. Use `--output` to save them elsewhere.

Run with `--help` to see the full usage.

## :page_with_curl: Definition Files

A definition file specifies the mode of operation (`spritesheet` or `atlas`), and a list of sprites to combine.

### Spritesheet

In spritesheet mode, all source images referenced by a definition file are padded to match the size of the first source image in the file. The resulting textures always have power-of-2 dimensions (the program chooses dimensions that waste as little space as possible).

If the first line ends with `team_color_mask`, a second spritesheet (`NAME_mask.tga`) is also built from the team color mask of each source image (`IMAGE_mask.tga`, written by the image extractor). The game uses this to determine which pixels should be drawn in team colors.

### Atlas

In atlas mode, source images of different sizes are arranged and packed together into the output texture, with the aim of wasting as little space as possible. A border is added around each image to help prevent texture bleeding.

As well as the texture, an atlas file is generated describing the position of each source image in the output texture.
