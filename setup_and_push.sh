#!/usr/bin/env bash
# =====================================================================
# setup_and_push.sh
# Automates folder structure creation, git init, and push to GitHub
# for the Autonomous Maze-Solving Robot project.
# =====================================================================

set -e  # exit immediately on any error

# ---------------------- CONFIG — EDIT THIS ---------------------------
REMOTE_URL="https://github.com/Ayuzzhman/Autonomous-maze-solver.git"
BRANCH_NAME="main"
COMMIT_MESSAGE="Initial commit: maze-solving robot firmware, wiring, and README"

# Source files expected in the current directory
README_SRC="README.md"
INO_SRC="maze_solver.ino"
IMAGE_SRC="circuit_diagram.jpeg"

# ---------------------- SAFETY CHECKS ---------------------------------
echo "🔍 Checking required files exist in current directory..."
for f in "$README_SRC" "$INO_SRC" "$IMAGE_SRC"; do
  if [ ! -f "$f" ]; then
    echo "❌ Missing required file: $f"
    echo "   Place it in this directory (or edit the script's *_SRC variables) before running."
    exit 1
  fi
done

if ! command -v git &> /dev/null; then
  echo "❌ git is not installed. Please install git and re-run."
  exit 1
fi

# ---------------------- FOLDER STRUCTURE -------------------------------
echo "📁 Creating folder structure..."
mkdir -p firmware
mkdir -p hardware

echo "📄 Moving files into place..."
cp "$INO_SRC" ./firmware/maze_solver.ino
cp "$IMAGE_SRC" ./hardware/circuit_diagram.jpeg

# ---------------------- GIT INIT & PUSH ---------------------------------
if [ ! -d ".git" ]; then
  echo "🔧 Initializing git repository..."
  git init
  git branch -M "$BRANCH_NAME"
else
  echo "ℹ️  Git repository already initialized, skipping init."
fi

echo "➕ Staging files..."
git add README.md firmware/maze_solver.ino hardware/circuit_diagram.jpeg

echo "✅ Committing..."
git commit -m "$COMMIT_MESSAGE" || echo "ℹ️  Nothing new to commit."

# Add remote only if not already present
if ! git remote get-url origin &> /dev/null; then
  echo "🔗 Adding remote origin: $REMOTE_URL"
  git remote add origin "$REMOTE_URL"
else
  echo "ℹ️  Remote 'origin' already set, skipping."
fi

echo "🚀 Pushing to GitHub ($BRANCH_NAME)..."
git push -u origin "$BRANCH_NAME"

echo "🎉 Done! Repository structure pushed:"
echo "   ├── README.md"
echo "   ├── firmware/maze_solver.ino"
echo "   └── hardware/circuit_diagram.jpeg"
