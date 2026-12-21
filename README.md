# Auto Deco

Adds decoration around selected objects in the Geometry Dash editor.
Targets Geode 6.1.0 and GD 2.2091. **Not yet compiled or tested in game.**

## Build on GitHub
1. Create a repository and upload these files, including `.github/workflows/build.yml`.
   That folder is hidden on some systems. If it does not upload, use
   "Add file > Create new file", type that path, and paste the contents.
2. Open the Actions tab and wait for the build.
3. Download the artifact for your platform and put the `.geode` file in Geode's mods folder.

## Build locally
`geode build`

## Use
Open a copy of a level, select objects and press **Deco**.
- **Styles:** pick a card, then **Preview** (count only) or **Decorate**.
- **AI Chat:** type a request, **Send**, then **Place**. **Undo** removes the last batch.

## Reference level
Enter a level ID to download it from the GD servers. The mod takes its most used
decoration objects and places them in your chosen style's pattern. It does not
copy the level's layout or colors.

## Verify in game (marked TODO in the code)
- Level download and decoration detection
- Object IDs for glow, accent, panel and backing
- The 90 unit Y offset
- One Undo press removes a whole batch
- Button placement in the editor
