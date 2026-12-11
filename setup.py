import pexpect
import sys

#run with
# python setup.py composition_cluster

filename: str = sys.argv[1]
maxPC: int = 20 if len(sys.argv) <= 2 else sys.argv[2]

with open(filename, "w") as file:
    for room in [211, 212]:
        for i in range(1, maxPC):
            pc = str(i) if i >= 10 else f"0{i}"
            addr = f"fst-o-i-{room}-{pc}"

            try:
                child = pexpect.spawn(f"ssh {addr}", encoding="utf-8", timeout=5)

                result = child.expect([
                    r"\(yes/no(/\[fingerprint\])?\)\?", # Host authenticity prompt
                    r"password:",                       # Password prompt
                    r"\$",                              # Shell prompt
                    r"#",                               # Root shell prompt
                    pexpect.EOF,                        # Connection closed
                    pexpect.TIMEOUT                     # Timeout
                ])

                if result == 0:
                    child.sendline("yes\n")
                    child.sendline("exit\n")
                    child.interact()
                    file.write(addr + ".unilim.fr\n")

                elif result in (1, 2, 3):
                    child.sendline("exit\n")
                    child.interact()
                    file.write(addr + ".unilim.fr\n")

                else:
                    print(f"{addr}: SSH connection failed or timed out.")

            except pexpect.exceptions.ExceptionPexpect as e:
                print(f"{addr}: SSH error: {e}")