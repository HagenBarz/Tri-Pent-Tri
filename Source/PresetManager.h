/*
  ==============================================================================

    PresetManager.h
    External XML Preset System for Tri-Pent-Tri (Haba the Jut Standard).

    - Stores XML presets in:
        <UserAppData>/Haba the Jut/Tri-Pent-Tri/Presets/
    - Automatically deploys categorized Factory presets on first launch and
      provides "Restore Factory Presets", "Open Presets Folder", and "Save Preset As...".
    - Excludes metering-only UI state ("meterMode") so loading a preset does
      not alter the user's Input/Output meter selection.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <vector>

namespace TriPentTriPresets
{

inline constexpr const char* kAllPresetParams[] = {
    "pentode",
    "triode",
    "saturation",
    "satIn",
    "harmonicsBand",
    "altTube",
    "calibration",
    "density",
    "air",
    "airIn",
    "outputGain"
};

struct FactoryPreset
{
    const char* category;
    const char* name;
    std::map<juce::String, float> values;
};

struct PresetEntry
{
    juce::File file;
    juce::String name;
    juce::String relativePath;
};

struct FolderNode
{
    juce::String name;
    std::vector<FolderNode> subFolders;
    std::vector<int> presetIndices;
};

//==============================================================================
inline const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> kPresets = []
    {
        auto makePreset = [] (const char* category,
                              const char* name,
                              float pentode,
                              float triode,
                              float saturation,
                              bool  satIn,
                              int   harmonicsBand,
                              bool  altTube,
                              int   calibration,
                              float density,
                              float air,
                              bool  airIn,
                              float outputGain) -> FactoryPreset
        {
            FactoryPreset p;
            p.category = category;
            p.name     = name;
            p.values   = {
                { "pentode",       pentode },
                { "triode",        triode },
                { "saturation",    saturation },
                { "satIn",         satIn ? 1.0f : 0.0f },
                { "harmonicsBand", static_cast<float> (harmonicsBand) },
                { "altTube",       altTube ? 1.0f : 0.0f },
                { "calibration",   static_cast<float> (calibration) },
                { "density",       density },
                { "air",           air },
                { "airIn",         airIn ? 1.0f : 0.0f },
                { "outputGain",    outputGain }
            };
            return p;
        };

        std::vector<FactoryPreset> list;
        list.reserve (18);

        // Band: 0 = Low, 1 = Flat, 2 = High | Calibration: 0 = Dark, 1 = Normal, 2 = Bright

        // --- 01 Init & Utility ---
        list.push_back (makePreset ("Init & Utility", "Default (Unity)",
            50.0f, 50.0f,  0.0f, true,  1, false, 1,   0.0f,  0.0f, false, 50.0f));
        list.push_back (makePreset ("Init & Utility", "Clean Tube Console",
            50.0f, 50.0f,  0.0f, false, 1, false, 1, -35.0f,  0.0f, false, 50.0f));
        list.push_back (makePreset ("Init & Utility", "Warm Dark Transformer",
            50.0f, 50.0f,  0.0f, false, 1, false, 0,  15.0f,  0.0f, false, 50.0f));
        list.push_back (makePreset ("Init & Utility", "Bright Studio Sheen",
            50.0f, 50.0f,  0.0f, false, 1, false, 2,   0.0f, 35.0f, true,  47.0f));

        // --- 02 Mix Bus & Mastering ---
        list.push_back (makePreset ("Mix Bus & Mastering", "Mastering Glue",
            54.0f, 54.0f, 22.0f, true,  1, false, 1,  15.0f, 25.0f, true,  35.0f));
        list.push_back (makePreset ("Mix Bus & Mastering", "Silky Mix Bus",
            58.0f, 52.0f, 30.0f, true,  1, false, 2,  25.0f, 45.0f, true,  32.0f));
        list.push_back (makePreset ("Mix Bus & Mastering", "Analog Tape Polish",
            60.0f, 56.0f, 28.0f, true,  0, false, 0,  35.0f,  0.0f, false, 31.0f));
        list.push_back (makePreset ("Mix Bus & Mastering", "Open Air Master",
            52.0f, 55.0f, 18.0f, true,  2, false, 2,  10.0f, 68.0f, true,  39.0f));

        // --- 03 Drums & Percussion ---
        list.push_back (makePreset ("Drums & Percussion", "Punchy Drum Bus",
            65.0f, 58.0f, 45.0f, true,  1, false, 1,  45.0f, 30.0f, true,  26.0f));
        list.push_back (makePreset ("Drums & Percussion", "Snare Crack & Bite",
            63.0f, 56.0f, 58.0f, true,  2, true,  2,  35.0f, 55.0f, true,  29.0f));
        list.push_back (makePreset ("Drums & Percussion", "Parallel Drum Smash",
            72.0f, 62.0f, 82.0f, true,  1, true,  1,  55.0f, 20.0f, true,  22.0f));

        // --- 04 Bass & Low End ---
        list.push_back (makePreset ("Bass & Low End", "Thick Sub Weight",
            58.0f, 56.0f, 55.0f, true,  0, false, 0,  40.0f,  0.0f, false, 29.0f));
        list.push_back (makePreset ("Bass & Low End", "Growling 12AX7 Bass",
            66.0f, 62.0f, 76.0f, true,  0, true,  1,  50.0f,  0.0f, false, 24.0f));

        // --- 05 Vocals & Guitars ---
        list.push_back (makePreset ("Vocals & Guitars", "Silky Vocal Presence",
            55.0f, 56.0f, 32.0f, true,  2, false, 2,  15.0f, 74.0f, true,  36.0f));
        list.push_back (makePreset ("Vocals & Guitars", "Warm Intimate Vocal",
            58.0f, 52.0f, 26.0f, true,  1, false, 0,  20.0f, 20.0f, true,  34.0f));
        list.push_back (makePreset ("Vocals & Guitars", "Rich Harmonic Guitars",
            62.0f, 62.0f, 50.0f, true,  1, false, 1,  30.0f, 40.0f, true,  27.0f));

        // --- 06 Creative & Drive ---
        list.push_back (makePreset ("Creative & Drive", "6U8A Triode Overdrive",
            76.0f, 82.0f,  0.0f, false, 1, false, 1,  60.0f,  0.0f, false, 23.0f));
        list.push_back (makePreset ("Creative & Drive", "Alt-Tube Full Saturation",
            70.0f, 68.0f, 100.0f, true, 1, true,  1,  65.0f, 35.0f, true,  22.0f));

        return list;
    }();

    return kPresets;
}

//==============================================================================
class PresetManager
{
public:
    static constexpr const char* kCompanyDir     = "Haba the Jut";
    static constexpr const char* kPluginDir      = "Tri-Pent-Tri";
    static constexpr const char* kPresetsDir     = "Presets";
    static constexpr const char* kXmlRootTag     = "TriPentTriPreset";
    static constexpr const char* kPluginTitle    = "Tri-Pent-Tri";
    static constexpr int         kFormatVersion  = 1;

    static juce::File getPresetsRootDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile (kCompanyDir)
            .getChildFile (kPluginDir)
            .getChildFile (kPresetsDir);
    }

    static juce::File getUserPresetsDirectory()
    {
        return getPresetsRootDirectory().getChildFile ("User");
    }

    void initialize()
    {
        std::lock_guard<std::mutex> lock (mutex_);
        getPresetsRootDirectory().createDirectory();
        getUserPresetsDirectory().createDirectory();
        writeFactoryPresetsLocked (false);
        rescanLocked();

        if (currentRelativePath_.isEmpty())
        {
            const int defIdx = findIndexByRelativePathLocked ("Init & Utility/Default (Unity)");
            if (defIdx >= 0)
            {
                currentIndex_ = defIdx;
                currentRelativePath_ = presets_[static_cast<size_t> (defIdx)].relativePath;
            }
            else if (! presets_.empty())
            {
                currentIndex_ = 0;
                currentRelativePath_ = presets_[0].relativePath;
            }
        }
    }

    void restoreFactoryPresets()
    {
        std::lock_guard<std::mutex> lock (mutex_);
        getPresetsRootDirectory().createDirectory();
        getUserPresetsDirectory().createDirectory();
        writeFactoryPresetsLocked (true);
        rescanLocked();
    }

    void rescan()
    {
        std::lock_guard<std::mutex> lock (mutex_);
        rescanLocked();
    }

    int getNumPresets() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return static_cast<int> (presets_.size());
    }

    int getCurrentPresetIndex() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return currentIndex_;
    }

    juce::String getCurrentPresetName() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (currentIndex_ >= 0 && currentIndex_ < static_cast<int> (presets_.size()))
            return presets_[static_cast<size_t> (currentIndex_)].name;
        if (currentRelativePath_.isNotEmpty())
            return currentRelativePath_.fromLastOccurrenceOf ("/", false, false);
        return "Default (Unity)";
    }

    juce::String getCurrentPresetRelativePath() const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        return currentRelativePath_;
    }

    juce::String getPresetDisplayPath (int index) const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (index < 0 || index >= static_cast<int> (presets_.size()))
            return "Default (Unity)";
        return presets_[static_cast<size_t> (index)].relativePath.replace ("/", " / ");
    }

    void setCurrentPresetByRelativePath (const juce::String& relPath, int fallbackIndex = 0)
    {
        std::lock_guard<std::mutex> lock (mutex_);
        if (relPath.isNotEmpty())
        {
            const int found = findIndexByRelativePathLocked (relPath);
            if (found >= 0)
            {
                currentIndex_ = found;
                currentRelativePath_ = presets_[static_cast<size_t> (found)].relativePath;
                return;
            }
            currentIndex_ = -1;
            currentRelativePath_ = relPath;
            return;
        }

        if (! presets_.empty())
        {
            const int clamped = std::clamp (fallbackIndex, 0, static_cast<int> (presets_.size()) - 1);
            currentIndex_ = clamped;
            currentRelativePath_ = presets_[static_cast<size_t> (clamped)].relativePath;
        }
    }

    bool loadPresetByIndex (juce::AudioProcessorValueTreeState& apvts, int index)
    {
        juce::File file;
        {
            std::lock_guard<std::mutex> lock (mutex_);
            if (presets_.empty())
                return false;
            const int clamped = std::clamp (index, 0, static_cast<int> (presets_.size()) - 1);
            file = presets_[static_cast<size_t> (clamped)].file;
            currentIndex_ = clamped;
            currentRelativePath_ = presets_[static_cast<size_t> (clamped)].relativePath;
        }
        return loadPresetFromFile (apvts, file);
    }

    bool loadPresetFromFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName (kXmlRootTag))
            return false;

        std::map<juce::String, float> loadedValues;
        for (auto* child : xml->getChildWithTagNameIterator ("PARAM"))
        {
            const auto id = child->getStringAttribute ("id");
            if (id.isNotEmpty() && child->hasAttribute ("value"))
                loadedValues[id] = static_cast<float> (child->getDoubleAttribute ("value"));
        }

        for (const char* paramID : kAllPresetParams)
        {
            auto* param = apvts.getParameter (paramID);
            if (param == nullptr)
                continue;

            const auto it = loadedValues.find (juce::String (paramID));
            if (it != loadedValues.end())
                param->setValueNotifyingHost (param->convertTo0to1 (it->second));
            else
                param->setValueNotifyingHost (param->getDefaultValue());
        }

        {
            std::lock_guard<std::mutex> lock (mutex_);
            const int idx = findIndexByFileLocked (file);
            if (idx >= 0)
            {
                currentIndex_ = idx;
                currentRelativePath_ = presets_[static_cast<size_t> (idx)].relativePath;
            }
            else
            {
                currentIndex_ = -1;
                currentRelativePath_ = makeRelativePath (file);
            }
        }
        return true;
    }

    bool savePresetToFile (const juce::AudioProcessorValueTreeState& apvts, const juce::File& targetFile)
    {
        auto file = targetFile;
        if (! file.hasFileExtension (".xml"))
            file = file.withFileExtension (".xml");

        file.getParentDirectory().createDirectory();

        auto xml = std::make_unique<juce::XmlElement> (kXmlRootTag);
        xml->setAttribute ("formatVersion", kFormatVersion);
        xml->setAttribute ("plugin", kPluginTitle);

        for (const char* paramID : kAllPresetParams)
        {
            if (auto* rawPtr = apvts.getRawParameterValue (paramID))
            {
                const float rawVal = rawPtr->load (std::memory_order_relaxed);
                auto* pElem = xml->createNewChildElement ("PARAM");
                pElem->setAttribute ("id", paramID);
                pElem->setAttribute ("value", formatFloat (rawVal));
            }
        }

        if (! xml->writeTo (file))
            return false;

        std::lock_guard<std::mutex> lock (mutex_);
        rescanLocked();
        const int idx = findIndexByFileLocked (file);
        if (idx >= 0)
        {
            currentIndex_ = idx;
            currentRelativePath_ = presets_[static_cast<size_t> (idx)].relativePath;
        }
        else
        {
            currentIndex_ = -1;
            currentRelativePath_ = file.getFileNameWithoutExtension();
        }
        return true;
    }

    void populatePopupMenu (juce::PopupMenu& menu, int presetIdBase = 100) const
    {
        std::lock_guard<std::mutex> lock (mutex_);
        populateMenuRecursive (menu, rootNode_, presetIdBase);
    }

    juce::File getSuggestedSaveDirectory() const
    {
        const auto userDir = getUserPresetsDirectory();
        userDir.createDirectory();

        std::lock_guard<std::mutex> lock (mutex_);
        if (currentIndex_ >= 0 && currentIndex_ < static_cast<int> (presets_.size()))
        {
            const auto parent = presets_[static_cast<size_t> (currentIndex_)].file.getParentDirectory();
            if (parent.isDirectory() && ! isFactoryCategoryName (parent.getFileName()))
                return parent;
        }
        return userDir;
    }

private:
    static bool isFactoryCategoryName (const juce::String& folderName)
    {
        for (const auto& fp : getFactoryPresets())
        {
            if (folderName.equalsIgnoreCase (fp.category))
                return true;
        }
        return folderName.equalsIgnoreCase ("Factory");
    }

    static juce::String formatFloat (float v)
    {
        if (std::abs (v - std::round (v)) < 1.0e-4f)
            return juce::String (v, 1);
        return juce::String (v, 3).trimCharactersAtEnd ("0");
    }

    static juce::String makeRelativePath (const juce::File& file)
    {
        const auto root = getPresetsRootDirectory();
        if (file.isAChildOf (root))
        {
            auto rel = file.getRelativePathFrom (root).replaceCharacter ('\\', '/');
            if (rel.endsWithIgnoreCase (".xml"))
                rel = rel.dropLastCharacters (4);
            return rel;
        }
        return file.getFileNameWithoutExtension();
    }

    static bool isValidPresetXmlFile (const juce::File& file)
    {
        if (! file.existsAsFile() || ! file.hasFileExtension (".xml"))
            return false;

        juce::FileInputStream in (file);
        if (! in.openedOk())
            return false;

        char header[256] {};
        const int bytesRead = in.read (header, static_cast<int> (sizeof (header) - 1));
        if (bytesRead <= 0)
            return false;

        return juce::String::fromUTF8 (header, bytesRead).contains (kXmlRootTag);
    }

    static std::unique_ptr<juce::XmlElement> buildXmlFromFactoryPreset (const FactoryPreset& p)
    {
        auto xml = std::make_unique<juce::XmlElement> (kXmlRootTag);
        xml->setAttribute ("formatVersion", kFormatVersion);
        xml->setAttribute ("plugin", kPluginTitle);

        for (const char* paramID : kAllPresetParams)
        {
            const auto it = p.values.find (paramID);
            if (it != p.values.end())
            {
                auto* e = xml->createNewChildElement ("PARAM");
                e->setAttribute ("id", paramID);
                e->setAttribute ("value", formatFloat (it->second));
            }
        }
        return xml;
    }

    void writeFactoryPresetsLocked (bool overwriteExisting)
    {
        const auto root = getPresetsRootDirectory();
        for (const auto& fp : getFactoryPresets())
        {
            const auto catDir = (fp.category != nullptr && fp.category[0] != '\0')
                              ? root.getChildFile (fp.category)
                              : root;
            catDir.createDirectory();
            const auto file = catDir.getChildFile (juce::String (fp.name) + ".xml");
            if (! overwriteExisting && file.existsAsFile())
                continue;
            if (auto xml = buildXmlFromFactoryPreset (fp))
                xml->writeTo (file);
        }
    }

    void rescanLocked()
    {
        const juce::String prevRelPath = currentRelativePath_;

        presets_.clear();
        rootNode_ = FolderNode {};
        rootNode_.name = kPresetsDir;

        const auto root = getPresetsRootDirectory();
        if (root.isDirectory())
            scanDirectoryRecursiveLocked (root, rootNode_, 0);

        if (prevRelPath.isNotEmpty())
            currentIndex_ = findIndexByRelativePathLocked (prevRelPath);
        else
            currentIndex_ = presets_.empty() ? -1 : 0;
    }

    void scanDirectoryRecursiveLocked (const juce::File& dir, FolderNode& node, int depth)
    {
        if (depth > 8)
            return;

        auto childDirs = dir.findChildFiles (juce::File::findDirectories, false);
        std::sort (childDirs.begin(), childDirs.end(),
                   [] (const juce::File& a, const juce::File& b)
                   {
                       // Keep "Init & Utility" first and "User" last for clean menu ordering
                       auto rank = [] (const juce::String& n) -> int
                       {
                           if (n.equalsIgnoreCase ("Init & Utility")) return 0;
                           if (n.equalsIgnoreCase ("User"))           return 2;
                           return 1;
                       };
                       const int ra = rank (a.getFileName());
                       const int rb = rank (b.getFileName());
                       if (ra != rb) return ra < rb;
                       return a.getFileName().compareNatural (b.getFileName()) < 0;
                   });

        for (const auto& subDir : childDirs)
        {
            if (subDir.isSymbolicLink() || subDir.getFileName().startsWithChar ('.'))
                continue;

            FolderNode subNode;
            subNode.name = subDir.getFileName();
            scanDirectoryRecursiveLocked (subDir, subNode, depth + 1);

            if (! subNode.presetIndices.empty() || ! subNode.subFolders.empty())
                node.subFolders.push_back (std::move (subNode));
        }

        auto childFiles = dir.findChildFiles (juce::File::findFiles, false, "*.xml");
        std::sort (childFiles.begin(), childFiles.end(),
                   [] (const juce::File& a, const juce::File& b)
                   {
                       return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0;
                   });

        for (const auto& f : childFiles)
        {
            if (! isValidPresetXmlFile (f))
                continue;

            const int idx = static_cast<int> (presets_.size());
            PresetEntry entry;
            entry.file = f;
            entry.name = f.getFileNameWithoutExtension();
            entry.relativePath = makeRelativePath (f);
            presets_.push_back (std::move (entry));
            node.presetIndices.push_back (idx);
        }
    }

    void populateMenuRecursive (juce::PopupMenu& menu, const FolderNode& node, int presetIdBase) const
    {
        for (const auto& sub : node.subFolders)
        {
            juce::PopupMenu subMenu;
            populateMenuRecursive (subMenu, sub, presetIdBase);
            menu.addSubMenu (sub.name, subMenu);
        }

        if (! node.subFolders.empty() && ! node.presetIndices.empty())
            menu.addSeparator();

        for (int idx : node.presetIndices)
        {
            const bool isCurrent = (idx == currentIndex_);
            menu.addItem (presetIdBase + idx,
                          presets_[static_cast<size_t> (idx)].name,
                          true,
                          isCurrent);
        }
    }

    int findIndexByRelativePathLocked (const juce::String& relPath) const
    {
        for (size_t i = 0; i < presets_.size(); ++i)
        {
            if (presets_[i].relativePath.equalsIgnoreCase (relPath))
                return static_cast<int> (i);
        }
        return -1;
    }

    int findIndexByFileLocked (const juce::File& file) const
    {
        for (size_t i = 0; i < presets_.size(); ++i)
        {
            if (presets_[i].file == file)
                return static_cast<int> (i);
        }
        return -1;
    }

    mutable std::mutex mutex_;
    std::vector<PresetEntry> presets_;
    FolderNode rootNode_;
    int currentIndex_ = -1;
    juce::String currentRelativePath_;
};

} // namespace TriPentTriPresets
