// KWin script: brings the Fallout 3 window to the front.
for (const window of workspace.windowList()) {
    if (window.resourceClass == "steam_app_22370" && window.normalWindow) {
        window.minimized = false;
        workspace.activeWindow = window;
    }
}
