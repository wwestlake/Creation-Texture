# Texture and the Engine: how Texture's outputs reach the Engine

Recorded 2026-12-05 with the change that made Texture name images by asset id. This describes Texture's side only;
the Engine's handling of Texture material graphs is the Engine's work.

## Images are named by asset, not by path

Wherever Texture stores an image choice (Texture Sample's `texture`, Load Image's `image`, Surface Map's source,
an image layer's source) it stores `asset:<id>`, the form the Engine's material loader requires
(Creation-Engine `Source/Material/MaterialAssets.cpp`). The helper is `Source/AssetReferences.h`.

- The stable asset id is used, not one version's id, so a Texture graph follows its images when they are updated.
  The Engine resolves either form.
- Graphs saved before this change hold project paths. They still load. Opening one upgrades every path that is a
  registered asset to its reference (the graph is marked changed; save to keep it), and saving always upgrades.
- A material is not saved while any of its images is not a registered asset, the same rule as the Engine.
- Saved materials, image graphs and rendered outputs record the images they use as asset dependencies.

## What the Engine can use from Texture today

- **Rendered outputs** (Graph > Render Outputs, or `texture.graph.render`): PNG `texture` assets. Use them in the
  Engine's Materials panel by asset.
- **Texture-set maps**: saving a Surface Map registers each map (base colour, normal, height, occlusion, roughness,
  ORM) as its own PNG `texture` asset at `<name>.texset/<file>`, named "<set> - <map>". Saving the set again makes a
  new revision of the same assets, so their ids do not change. The per-version copies in `<name>.texset/v<n>/` are
  still written for the set's history.
- **The texture-set manifest** (`<name>.texset.json`) is now a `metadata` asset, not a `texture`, so it no longer
  appears in the Engine's texture picker. Each map's entry in it names its asset (`asset`, `assetVersionId`,
  `assetPath`). Sets saved before this change keep their old catalog entry until they are saved again.

## Opening a specific project

`--project <id>` (or `--project=<id>`) at launch opens that project. If it cannot be opened, Texture says so and opens
no other project. Without it, Texture opens the most recently modified project, as before.

## Virtual Engineer tools for a whole job

Besides the graph-editing tools: `texture.project.list`, `texture.project.current`, `texture.project.open`,
`texture.images.list`, `texture.graph.list`, `texture.graph.open`, `texture.graph.new`, `texture.graph.save`,
`texture.graph.render`. Opening a project or graph, or starting a new one, is refused while the open graph has unsaved
changes.
