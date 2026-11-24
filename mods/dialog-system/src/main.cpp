// Dialog System - conversations with NPCs for Domino graphs. See README.md.
#include "conversation.h"
#include "engine/frame.h"
#include "fcse_api.h"

extern "C" __declspec(dllexport) bool FCSE_Load(const FCSE_PluginAPI* api) {
    return api->apiVersion == FCSE_API_VERSION && FCSE::Bind(api) &&
           DialogSystem::Conversation::Install() && DialogSystem::Frame::Install(&DialogSystem::Conversation::Tick);
}
