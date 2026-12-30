function say(w){ print("FO3FOCUS|" + (w ? w.resourceClass : "none")); }
workspace.windowActivated.connect(say); say(workspace.activeWindow);
