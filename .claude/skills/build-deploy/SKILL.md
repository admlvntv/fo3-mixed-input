---
name: build-deploy
description: Build the plugin, deploy the DLL to the Fallout 3 folder and clear the old log. Use before a test run, or when the user asks to build, deploy or install the plugin.
---

1. Run `scripts/build.sh`. Stop if it fails or does not print `verified:`. Never
   deploy an older DLL in its place.
2. Run `scripts/deploy.sh --clear-log`. Ask the user to close the game first if it
   is running.
3. Report the deployed path and any warning the script printed.
4. Ask the user to launch the game. Do not launch it yourself. Once they have run
   it, use the `log-triage` skill.
