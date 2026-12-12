#pragma once

#include <JuceHeader.h>
#include <TextureSet.h>
#include <creation/assets/ProjectAssetService.h>
#include <creation/assets/ProjectSession.h>

// A texture set's maps as project texture assets, so a consumer that takes images by asset id (the Engine's Materials
// panel and material graphs, Creation-Engine Source/Material/MaterialAssets.cpp) can use each one directly.
//
// The set's manifest is a document, not an image, so it is saved as a metadata asset; before this, it was saved as a
// texture and showed up in the Engine's texture picker, where choosing it failed. Each map (base colour, normal, height,
// occlusion, roughness, ORM) is registered as a texture asset at a stable path, <name>.texset/<file>, so its asset id
// stays the same across saves of the set and each save is a new revision of the same asset. The per-version copies
// in <name>.texset/v<revision>/ are still written as before, for the manifest's history.
namespace texture_set_assets
{
// Registers pack's maps as texture assets (the caller commits) and returns the manifest with each map's entry naming its
// asset ("asset": "asset:<id>", "assetVersionId", "assetPath"), ready to save, plus the map assets as dependencies.
bool publishMaps(creation::assets::ProjectSession& session, const texture_set::Pack& pack, const juce::String& setName,
                 juce::MemoryBlock& manifestOut, juce::Array<creation::assets::AssetDependency>& dependenciesOut,
                 juce::String& error);

// The display word for a map role ("baseColor" -> "base colour").
juce::String roleTitle(const juce::String& role);
}
