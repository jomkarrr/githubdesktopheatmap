# Configuration Guide

GitHub Desktop Heatmap is configured through the Windhawk Settings panel.

## 1. GitHub Username

Enter the GitHub username whose contribution calendar you want to display.

Example:

```text
your-username
```

Each user should enter their own GitHub username.

---

## 2. GitHub Token

Enter your own GitHub personal access token.

```text
your-token
```

The token is used to authenticate requests to the GitHub API.

### Security

Never put your token directly into the `.cpp` source code.

Never commit your token to GitHub.

Enter your token through the Windhawk Settings panel instead.

---

## 3. Refresh Interval

Controls how often GitHub contribution data is refreshed.

Example:

```text
60
```

This means the contribution data is refreshed every 60 minutes.

---

## 4. Square Size

Controls the size of each contribution square.

- Higher value = larger squares
- Lower value = smaller squares

---

## 5. Square Gap

Controls the spacing between contribution squares.

- Higher value = more space between squares
- Lower value = tighter squares

---

## 6. X Position

Controls the horizontal position of the heatmap on the desktop.

Increase the value to move the heatmap horizontally.

---

## 7. Y Position

Controls the vertical position of the heatmap on the desktop.

Increase the value to move the heatmap vertically.

---

## 8. Show Labels

Controls whether month and weekday labels are displayed.

```text
ON  = labels visible
OFF = labels hidden
```

---

## Example Configuration

```text
GitHub Username: your-username
GitHub Token:    your-token

Refresh Interval: 60
Square Size:      11
Square Gap:       3

X Position: 40
Y Position: 40

Show Labels: ON
```

These are example values. Users can customize them according to their desktop.

---

## Recommended Starting Configuration

```text
Refresh Interval: 60
Square Size:      11
Square Gap:       3
X Position:       40
Y Position:       40
Show Labels:      ON
```

Adjust the values until the heatmap fits your desktop.

---

## Troubleshooting

### Username is not working

Check that the GitHub username is spelled correctly.

### Contributions are not loading

Check:

1. Your GitHub username is correct.
2. Your GitHub token is valid.
3. Your computer has an internet connection.
4. The Windhawk mod is enabled.

### Heatmap is in the wrong position

Adjust:

```text
X Position
Y Position
```

### Heatmap is too large or too small

Adjust:

```text
Square Size
Square Gap
```

### Labels are distracting

Set:

```text
Show Labels → OFF
```

---

## Important Security Rule

**Never share or commit your GitHub personal access token.**

Every user should configure their own GitHub username and token through Windhawk.
