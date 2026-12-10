"""Starts the C++ server program and exchanges one-line text commands with it.

This is the only file in the GUI that knows how the protocol looks on the wire
(section 11 of the spec). The tabs call send() and get back plain Python values.
"""
import subprocess


class BackendClient:
    """Owns the server process. One command is sent, then its whole answer is read."""

    def __init__(self, server_path):
        self.process = subprocess.Popen(
            [server_path],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
            bufsize=1,
        )

    def send(self, command_line):
        """Sends one command. Returns (ok, message, data_lines).

        ok is True for OK, False for ERROR. message is the text after "OK|" or
        "ERROR|" (may be empty). data_lines are the lines between the first line and END.
        """
        self.process.stdin.write(command_line + "\n")
        self.process.stdin.flush()
        lines = []
        while True:
            line = self.process.stdout.readline()
            if line == "":
                # The server closed its output: it crashed or was stopped.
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
        """Asks the server to quit and waits for it, so no process is left behind."""
        if self.process.poll() is not None:
            return
        try:
            self.send("QUIT")
            self.process.wait(timeout=2)
        except (OSError, subprocess.TimeoutExpired):
            self.process.kill()


def split_fields(data_line):
    """Splits one data line such as "POST|1|soup|..." into its fields (empty ones kept)."""
    return data_line.split("|")
