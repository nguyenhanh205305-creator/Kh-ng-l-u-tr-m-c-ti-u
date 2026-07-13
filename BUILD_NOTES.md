# Build Notes

## Known Issues

### npm run dist - File Lock on Windows

**Issue:** `npm run dist` fails with `EBUSY: resource busy or locked, unlink 'dist\win-unpacked.tmp\resources\default_app.asar'`

**Root Cause:** Windows file locking during electron-builder extraction, typically caused by:
- Real-time antivirus scanning of temp directories
- File indexing services (Windows Search)
- System backup or sync tools (OneDrive, etc.)

**Workarounds:**

1. **Recommended: Use GitHub Actions (CI/CD)**
   - Push repository to GitHub
   - CI workflow `.github/workflows/windows-smoke-test.yml` already configured
   - Builds complete successfully on clean GitHub Actions Windows runners
   - No antivirus interference; generates installer automatically

2. **Local Build - Antivirus Exclusion:**
   - Add `dist/` and `native/build/` folders to Windows Defender exclusions
   - Or temporarily disable real-time scanning during build
   - Command to exclude from Windows Defender:
     ```powershell
     Add-MpPreference -ExclusionPath "C:\LIVE-VOCAL-PRO-Windows-Fixed\LIVE-VOCAL-PRO-Windows\dist"
     Add-MpPreference -ExclusionPath "C:\LIVE-VOCAL-PRO-Windows-Fixed\LIVE-VOCAL-PRO-Windows\native\build"
     ```

3. **Alternative - Use pack mode:**
   - Creates unpacked app without NSIS installer
   - Still encounters same file lock during extraction
   - Not recommended until antivirus exclusion is applied

**Development Impact:** None - `npm run dev` works perfectly for development. Only distribution packaging is affected.

**Status:** Ready for CI/CD deployment; local packaging requires antivirus configuration.
