# GitHub Setup Guide

## Prerequisites
- GitHub account (free tier works)
- Repository initialized locally (✅ already done)

## Steps

### 1. Create GitHub Repository
1. Go to [github.com/new](https://github.com/new)
2. Fill in:
   - **Repository name:** `LIVE-VOCAL-PRO` (or similar)
   - **Description:** Windows Electron app with JUCE audio DSP engine
   - **Visibility:** Public or Private (your choice)
3. Click "Create repository"
4. Copy the repository URL (HTTPS or SSH)

### 2. Add Remote & Push (PowerShell)
```powershell
cd 'C:\LIVE-VOCAL-PRO-Windows-Fixed\LIVE-VOCAL-PRO-Windows'

# Add GitHub as remote
git remote add origin https://github.com/YOUR-USERNAME/LIVE-VOCAL-PRO.git
# OR if using SSH:
# git remote add origin git@github.com:YOUR-USERNAME/LIVE-VOCAL-PRO.git

# Push existing commits
git branch -M main
git push -u origin main
```

### 3. GitHub Actions Will Automatically:
- Run on every push to `main`
- Build native DSP engine with MSVC
- Run npm audit (verify 0 vulnerabilities)
- Execute smoke tests
- Create Windows installer in `.nsis` format
- Archive `LiveVocalNative.exe`
- All without file lock issues on clean runner

### 4. Download Built Artifacts
1. Go to your GitHub repo → "Actions" tab
2. Click latest workflow run
3. Scroll down to "Artifacts" section
4. Download `windows-installer` or `LiveVocalNative-artifacts`

## Alternative: Use GitHub via Browser
If you prefer not to use git commands:
1. Visit [github.com](https://github.com) (logged in)
2. Click "+" → "Import repository"
3. Input: `file:///C:/LIVE-VOCAL-PRO-Windows-Fixed/LIVE-VOCAL-PRO-Windows/.git`
4. Fill repository details and import

## Current Workflow Status
✅ `.github/workflows/windows-smoke-test.yml` - Ready to run
- Triggers on push to `main` or PR to `main`
- Builds everything including NSIS installer
- Publishes artifacts automatically
