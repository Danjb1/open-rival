# Texture Builder

A utility program for building textures from individual indexed TGA sprites.

## :wrench: Setup

This application requires a list of definition files, which can be found in the [`dist`](/dist/setup/definitions) folder.

The source sprites should be placed in an `images` folder.

## :runner: Run

This will output textures to a `textures` directory.

```
texture-builder.exe DEFINITIONS_DIR
```

To build a single texture, pass a definition file instead of a directory:

```
texture-builder.exe DEFINITION_FILE
```

## :page_with_curl: Definition Files

A definition file specifies the mode of operation (`spritesheet` or `atlas`), and a list of sprites to combine.

### Spritesheet

In spritesheet mode, all source images referenced by a definition file are padded to match the size of the first source image in the file. The resulting textures always have power-of-2 dimensions (the program chooses dimensions that waste as little space as possible).

### Atlas

In atlas mode, source images of different sizes are arranged and packed together into the output texture, with the aim of wasting as little space as possible. A border is added around each image to help prevent texture bleeding.

As well as the texture, an atlas file is generated describing the position of each source image in the output texture.
