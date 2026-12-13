# Development Hints

Everyday Git and VS Code commands for this repository.

### 1. Clone the repository
```
git clone https://github.com/naveenkumar-balasubramanian/Knowledge-Nexus.git
cd Knowledge-Nexus
```

### 2. Get the latest changes
```
git pull origin main
```

### 3. Open the project in VS Code
```
code .
```
(Edit your files inside VS Code.)

### 4. Check which files were modified
```
git status
```

### 5. Stage your changes
```
git add .
```

### 6. Commit your changes with a descriptive message
```
git commit -m "Update code with my edits"
```

### 7. Push the changes to GitHub
```
git push origin main
```

### Working on a branch (optional)
```
git fetch origin
git checkout <branch-name>
git push origin <branch-name>
```

### See the commands you typed (Windows Command Prompt)
```
doskey /history
```

## Resources

```
1. Introduction to agent skills - https://anthropic.skilljar.com/introduction-to-agent-skills
2. TODO
```

## General 
### How to update the Tokens
Generate the Tokens in Github: Settings -> Developer Settings -> Personal access tokens -> Tokens (classic) -> Generate new token (classic)

```
git remote set-url origin https://naveenkumar-balasubramanian:YOUR_TOKEN@github.com/naveenkumar-balasubramanian/Knowledge-Nexus.git
```

### How to check SSH connection
```
ssh -T git@github.com
```
You should be seeing - Hi naveenkumar-balasubramanian! You've successfully authenticated, but GitHub does not provide shell access.

## Trouble Shooting
When HTTPS token authentication continues returning a 403 error despite updating the token, it usually means Git is overriding your token with cached credentials stored in the Windows Credential Manager or Git Credential Manager, or the token missing explicit write scope for that specific repository.

Switching to SSH bypasses the HTTPS credential caching issue entirely and gives you a reliable, permanent setup.

Solution 1: Switch to SSH (Fastest & Guaranteed Fix)
Since you already verified your SSH host key earlier, switch the remote URL to SSH:

### Set the remote URL to SSH:

```
git remote set-url origin git@github.com:naveenkumar-balasubramanian/Knowledge-Nexus.git
```

### Test your SSH connection:

```
ssh -T git@github.com
```

### Push to GitHub:

```
git push -u origin main
```

## Author
Naveenkumar Balasubramanian \
Cybersecurity Researcher
