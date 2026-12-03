import tkinter as tk
import subprocess
import threading
import queue
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CLI = ROOT / "build/core/deadnet_speed_test_cli"

BG = "#101216"
CARD = "#1b1f26"
RED = "#ff3548"
WHITE = "#eeeeee"
GRAY = "#9299a3"

root = tk.Tk()
root.title("DEAD.NET | Speed Test")
root.geometry("480x430")
root.configure(bg=BG)
root.resizable(False, False)

messages = queue.Queue()
running = False

logo = tk.Frame(root, bg=BG)
logo.pack(pady=(20, 0))

tk.Label(logo, text="DEAD", font=("Arial", 24, "bold"), fg=WHITE, bg=BG).pack(side="left")

tk.Label(logo, text=".NET", font=("Arial", 24, "bold"), fg=RED, bg=BG).pack(side="left")

tk.Label(root, text="NETWORK SPEED TEST", font=("Arial", 9), fg=GRAY, bg=BG).pack()

status = tk.Label(root, text="READY", font=("Arial", 11, "bold"), fg=GRAY, bg=BG)
status.pack(pady=12)

bar = tk.Canvas(root, width=410, height=8, bg=CARD, highlightthickness=0)
bar.pack(pady=5)

fill = bar.create_rectangle(0, 0, 0, 8, fill=RED, width=0)

metrics = {}

for name, unit in [("DOWNLOAD", "Mbps"), ("UPLOAD", "Mbps"), ("PING", "ms"), ("JITTER", "ms"), ("PACKET LOSS", "%"),]:
    
    card = tk.Frame(root, bg=CARD, padx=15, pady=7)
    card.pack(fill="x", padx=35, pady=3)

    tk.Label(card, text=name, bg=CARD, fg=GRAY, font=("Arial", 9)).pack(side="left")

    value = tk.Label(card, text=f"— {unit}", bg=CARD, fg=WHITE, font=("Arial", 11, "bold"))
    value.pack(side="right")
    metrics[name] = value

def run_test():
    try:
        process = subprocess.Popen([str(CLI)], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)

        for line in process.stdout:
            messages.put(line.rstrip())

        messages.put(f"EXIT\t{process.wait()}")

    except Exception as error:
        messages.put(f"ERROR\t{error}")

def start_test():
    global running

    if running:
        return

    if not CLI.is_file():
        status.config(text="CLI NOT FOUND", fg=RED)
        return

    running = True
    button.config(state="disabled")
    status.config(text="TEST RUNNING", fg=RED)
    bar.coords(fill, 0, 0, 0, 8)

    for name, value in metrics.items():
        unit = "%" if name == "PACKET LOSS" else ("Mbps" if name in ("DOWNLOAD", "UPLOAD") else "ms")
        value.config(text=f"— {unit}")

    threading.Thread(target=run_test, daemon=True).start()

def update():
    global running

    while not messages.empty():
        line = messages.get()
        parts = line.split("\t")
        key = parts[0]

        if key == "PROGRESS" and len(parts) >= 3:
            percent = float(parts[2])
            bar.coords(fill, 0, 0, 410 * percent / 100, 8)
            status.config(text=f"{parts[1]} — {percent:.0f}%")

        elif key in ("DOWNLOAD", "UPLOAD", "PING", "JITTER", "LOSS"):
            names = {
                "DOWNLOAD": "DOWNLOAD",
                "UPLOAD": "UPLOAD",
                "PING": "PING",
                "JITTER": "JITTER",
                "LOSS": "PACKET LOSS"
            }
            units = {
                "DOWNLOAD": "Mbps", "UPLOAD": "Mbps",
                "PING": "ms", "JITTER": "ms", "LOSS": "%"
            }
            name = names[key]
            metrics[name].config(text=f"{float(parts[1]):.2f} {units[key]}")

        elif key == "RESULT":
            success = parts[1] == "SUCCESS"
            status.config(text="TEST COMPLETED" if success else "TEST FAILED", fg=WHITE if success else RED)

        elif key == "ERROR":
            status.config(text=line[6:][:45], fg=RED)

        elif key == "EXIT":
            running = False
            button.config(state="normal")

    root.after(100, update)

button = tk.Button(root, text="START TEST", command=start_test, bg=RED, fg=WHITE, activebackground="#cc2638", activeforeground=WHITE, font=("Arial", 11, "bold"), relief="flat", padx=25, pady=10, cursor="hand2")
button.pack(pady=12)

root.after(100, update)
root.mainloop()
