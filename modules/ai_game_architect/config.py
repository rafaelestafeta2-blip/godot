def can_build(env, platform):
    # Editor-only autonomous game architect tooling.
    # Includes desktop editors and the Android editor (arm64 + Vulkan).
    return env.editor_build


def configure(env):
    # No special flags required; module uses Editor*/HTTPRequest APIs available in editor builds.
    # On Android editor, safe-area + touch sizing are handled at runtime (AIGameThemeFactory).
    pass


def get_doc_classes():
    return [
        "AIGameArchitectTools",
        "AIGameAssetLibrary",
        "AIGameAutocorrector",
        "AIGameEngineKnowledge",
        "AIGameGameScaffolder",
        "AIGameGeminiClient",
        "AIGameGitHubImport",
        "AIGameHUDBuilder",
        "AIGameHUDClone",
        "AIGameMCPServer",
        "AIGameOrchestrator",
        "AIGameThemeFactory",
        "AIGameWorld3D",
    ]


def get_doc_path():
    return "doc_classes"
