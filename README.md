# 🟩 GitHub Desktop Heatmap

> Your GitHub contribution graph. **On your Windows desktop.**

A lightweight **Windhawk tool mod** that brings your GitHub contribution calendar directly to the Windows desktop.

It uses the **GitHub GraphQL API** to fetch real contribution data and renders a GitHub-style heatmap using native **Win32/GDI** drawing.

![GitHub Desktop Heatmap](screenshots/desktop-heatmap.png)

---

## ✨ Features

- 🟩 Real GitHub contribution data
- 🎨 GitHub contribution colors
- 📅 One-year contribution calendar
- 🖥️ Desktop overlay
- 🔄 Automatic contribution refresh
- 🏷️ Month and weekday labels
- 📐 Configurable size and spacing
- 📍 Configurable desktop position
- 🪶 Lightweight native Win32 rendering
- 🔐 User-provided GitHub credentials
- 🖱️ Click-through desktop overlay
- ⚡ Runs as a Windhawk tool mod

---

## 🖥️ Preview

### Desktop Heatmap

> Screenshot coming soon.

![Desktop Heatmap](screenshots/desktop-heatmap.png)

### Windhawk Configuration

> Screenshot coming soon.

![Windhawk Settings](screenshots/windhawk-settings.png)

---

## 🚀 Installation

### Requirements

- Windows 10 / 11
- [Windhawk](https://windhawk.net/)
- A GitHub account
- Internet connection

### Install from this repository

1. Download `github-desktop-heatmap.wh.cpp` from this repository.
2. Open **Windhawk**.
3. Create a new mod or open the mod source editor.
4. Paste the contents of `github-desktop-heatmap.wh.cpp`.
5. Compile the mod.
6. Open the mod settings.
7. Enter your GitHub username.
8. Enter your GitHub personal access token.
9. Enable the mod.

The heatmap should appear on your desktop.

---

## ⚙️ Configuration

The mod exposes the following Windhawk settings:

| Setting | Default | Description |
|---|---:|---|
| GitHub Username | — | GitHub account whose contributions are displayed |
| GitHub Token | — | Personal access token used for the GitHub API |
| Refresh Interval | `60` min | How often contribution data is refreshed |
| Square Size | `11` px | Size of each contribution cell |
| Square Gap | `3` px | Space between cells |
| X Position | `40` px | Horizontal position |
| Y Position | `40` px | Vertical position |
| Show Labels | `true` | Show month and weekday labels |

### Example

```text
GitHub Username: your-github-username
GitHub Token:    your-token
Refresh Interval: 60
Square Size:     11
Square Gap:      3
X Position:      40
Y Position:      40
Show Labels:     ON
```

---
> Last updated: 18 Dec 2026
> Status: Open for improvements.
> Focus: Small, steady improvements.
