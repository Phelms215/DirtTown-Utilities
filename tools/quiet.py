"""How many processes to use: all cores, or three while somebody plays. With all of them the game drops to half its frames."""
import os, subprocess
def workers():
    try: plays = b'dirttown.exe' in subprocess.run(['tasklist.exe', '/FI', 'IMAGENAME eq dirttown.exe'], capture_output=True, timeout=10).stdout
    except (OSError, subprocess.TimeoutExpired): plays = False
    return 3 if plays else os.cpu_count()
