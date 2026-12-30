// KWin script: writes the focused window's class to the journal, now and on every change.
function report(window) {
    print("FO3FOCUS|" + (window ? window.resourceClass : "none"));
}

workspace.windowActivated.connect(report);
report(workspace.activeWindow);
