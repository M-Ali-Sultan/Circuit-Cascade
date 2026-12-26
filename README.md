# Circuit-Cascade
A console-based puzzle strategy game built in C++ featuring circuit routing, multi-stage cascade combos, and self-healing save files.
⚡⚡ Circuit Cascade

A console-based C++ puzzle strategy game where you route energy from a power source (S) to batteries (B) on an 8x8 grid before running out of moves.

🎮 Gameplay & Mechanics

• Goal: Rotate and swap wire tiles (|, -, +, T) to connect S to B and beat the level's target score.
• Color Feedback:
	• Yellow (*): Powered wire connected to S.
	• White: Connected wire path without active power.
	• Red: Powered wire leading to a dead end.
• Cascades: Completing a circuit clears powered tiles, adds points (tiles × 10 × multiplier + 100 per battery), and drops new tiles—triggering chain reactions with up to 3x multipliers.

⌨️ Controls

• R row col — Rotate a tile 90° clockwise (1 move)
• S row col dir — Swap a tile with a neighbor U/D/L/R (1 move)
• H — Get a free move hint (limited per level)
• HELP — View in-game rules and controls
• Q — Quit current level

🛠️ Key Features

• 4 Difficulty Levels: First Spark, Twin Cells, Power Grid, and Ultimate Grid with tighter move limits and higher score targets.
• Self-Healing High Scores: Automatically creates a save file if missing, or alerts the player and resets safely if file corruption is detected.
• Input Validation: Case-insensitive command parsing with full boundary checks.

🚀 How to Play

• Download & Run (Windows): Grab CircuitCascade.exe from the Releases section on the right and double-click to play—no setup required. (If Windows Defender shows a prompt, click More info → Run anyway).
• Source Code: The raw .cpp file is included in this repository for anyone who wants to inspect or compile the code directly.
