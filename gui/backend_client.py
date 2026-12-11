import subprocess


class BackendClient:
    def __init__(self, server_path):
        self.process = subprocess.Popen(
            [server_path],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
            bufsize=1,
        )

    def send(self, command_line):
        self.process.stdin.write(command_line + "\n")
        self.process.stdin.flush()
        lines = []
        while True:
            line = self.process.stdout.readline()
            if line == "":
                return False, "The server stopped responding", []
            line = line.strip()
            if line == "END":
                break
            lines.append(line)
        first = lines[0]
        data_lines = lines[1:]
        if first.startswith("ERROR"):
            return False, first[len("ERROR|"):], data_lines
        return True, first[len("OK|"):], data_lines

    def close(self):
        if self.process.poll() is not None:
            return
        try:
            self.send("QUIT")
            self.process.wait(timeout=2)
        except (OSError, subprocess.TimeoutExpired):
            self.process.kill()


def split_fields(data_line):
    return data_line.split("|")
