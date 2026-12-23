#include "TextureSetAssets.h"
#include "AssetReferences.h"

namespace texture_set_assets
{
juce::String roleTitle(const juce::String& role)
{
    if (role == "baseColor") return "base colour";
    if (role == "occlusionRoughnessMetallic") return "ORM";
    return role;
}

bool publishMaps(creation::assets::ProjectSession& session, const texture_set::Pack& pack, const juce::String& setName,
                 juce::MemoryBlock& manifestOut, juce::Array<creation::assets::AssetDependency>& dependenciesOut,
                 juce::String& error)
{
    auto manifest = juce::JSON::parse(pack.manifest.bytes.toString());
    auto* maps = manifest["maps"].getDynamicObject();
    if (maps == nullptr)
    {
        error = "The texture set's manifest lists no maps.";
        return false;
    }

    // <base><slug>.texset.json -> <base><slug>.texset/
    const auto folder = pack.manifest.logicalPath.upToLastOccurrenceOf(".json", false, false) + "/";
    for (const auto& property : maps->getProperties())
    {
        const auto role = property.name.toString();
        auto* entry = property.value.getDynamicObject();
        if (entry == nullptr)
            continue;
        const auto versionedPath = entry->getProperty("path").toString();
        const texture_set::File* file = nullptr;
        for (const auto& candidate : pack.maps)
            if (candidate.logicalPath == versionedPath)
                file = &candidate;
        if (file == nullptr)
        {
            error = "The " + roleTitle(role) + " map (" + versionedPath + ") is not in the set.";
            return false;
        }

        creation::assets::ProjectAssetService::ImportOptions options;
        options.kind = creation::assets::AssetKind::texture;
        options.displayName = setName + " - " + roleTitle(role);
        options.logicalPath = folder + versionedPath.fromLastOccurrenceOf("/", false, false);
        options.mediaType = "image/png";
        options.category = "texture-set-map";
        options.sourceApp = "Djehuti Texture";
        options.sourceTool = "Surface Map";
        options.description = "The " + roleTitle(role) + " map of texture set " + setName + " (colour space "
                              + (entry->hasProperty("colorSpace") ? entry->getProperty("colorSpace") : entry->getProperty("colourSpace")).toString() + ").";
        options.tags = { "texture-set-map", "texture-set:" + setName, "role:" + role };
        // The normal-map convention travels with the asset (docs/NORMAL_MAP_CONVENTION.md in Creation-Engine): a material that samples
        // this map is corrected automatically when it is tagged normal:directx.
        {
            const auto space = (entry->hasProperty("colorSpace") ? entry->getProperty("colorSpace") : entry->getProperty("colourSpace")).toString();
            if (role == "normal" && space.endsWith("-directx")) options.tags.add("normal:directx");
            else if (role == "normal" && space.endsWith("-opengl")) options.tags.add("normal:opengl");
        }

        creation::assets::AssetDescriptor saved;
        if (! creation::assets::ProjectAssetService::saveGeneratedAsset(session, file->bytes, options, saved, error))
        {
            error = "Could not register the " + roleTitle(role) + " map: " + error;
            return false;
        }
        entry->setProperty("asset", asset_refs::make(saved));
        entry->setProperty("assetVersionId", juce::String(saved.versionId));
        entry->setProperty("assetPath", juce::String(saved.logicalPath));
        dependenciesOut.addIfNotAlreadyThere({ saved.id, saved.versionId });
    }

    const auto json = juce::JSON::toString(manifest, false);
    manifestOut = juce::MemoryBlock(json.toRawUTF8(), json.getNumBytesAsUTF8());
    return true;
}
}
