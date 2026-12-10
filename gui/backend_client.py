import subprocess


class BackendClient:
    """Starts the C++ server subprocess and exchanges pipe-delimited commands."""

    def __init__(self, server_path):
        self.process = subprocess.Popen(
            [server_path],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
            bufsize=1,
        )

    def send(self, command_line):
        """Send one command line and return (ok, message, data_lines)."""
        if self.process.poll() is not None:
            return False, "Backend server is not running.", []

        self.process.stdin.write(command_line + "\n")
        self.process.stdin.flush()

        lines = []
        while True:
            raw = self.process.stdout.readline()
            if raw == "":
                return False, "Backend server closed unexpectedly.", []
            line = raw.rstrip("\r\n")
            if line == "END":
                break
            lines.append(line)

        if not lines:
            return False, "Empty response from backend server.", []

        header = lines[0]
        data_lines = lines[1:]
        if header == "OK":
            return True, "", data_lines
        if header.startswith("OK|"):
            return True, header[3:], data_lines
        if header.startswith("ERROR|"):
            return False, header[6:], data_lines
        return False, "Unexpected response: " + header, data_lines

    def close(self):
        """Politely ask the server to quit and wait for it to exit."""
        if self.process.poll() is not None:
            return
        try:
            self.send("QUIT")
        except OSError:
            pass
        try:
            self.process.wait(timeout=2)
        except subprocess.TimeoutExpired:
            self.process.terminate()
