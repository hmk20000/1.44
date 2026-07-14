---
name: build
description: Build the Shrinking Window game (src/main.c -> bin/game.exe) using build.bat and report the result. Use when the user asks to build, compile, or rebuild the game, or after making code changes that need verification.
---

# Build

Compile the project and report the result concisely.

## Steps

1. Run `build.bat` from the project root:
   ```powershell
   Set-Location "c:\Users\G\Desktop\ming\git\1.44"
   & ".\build.bat" 2>&1
   ```

2. If the build fails:
   - Show the compiler errors/warnings.
   - Do not attempt fixes unless asked — just report what failed.

3. If the build succeeds:
   - Report `bin\game.exe` size in KB:
     ```powershell
     Get-Item "c:\Users\G\Desktop\ming\git\1.44\bin\game.exe" | Select-Object Name, @{N="Size(KB)";E={[math]::Round($_.Length/1KB,1)}}
     ```
   - Mention the size relative to the 1.44MB project budget if it's notably large (e.g. >300KB).

Keep the report to 1-3 lines. No need to re-explain the build flags.
