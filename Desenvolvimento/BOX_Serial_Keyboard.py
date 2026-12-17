#!/usr/bin/env python3
# BOX Serial Keyboard — controle do BOX OS pelo USB/Serial
# Instale: python -m pip install pyserial

import tkinter as tk
from tkinter import ttk, messagebox
import serial
from serial.tools import list_ports

BAUD = 115200

class BoxSerialKeyboard:
    def __init__(self, root):
        self.root = root
        self.root.title("BOX Serial Keyboard")
        self.root.geometry("520x570")
        self.root.minsize(440, 500)
        self.ser = None

        style = ttk.Style()
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass

        main = ttk.Frame(root, padding=14)
        main.pack(fill="both", expand=True)

        ttk.Label(main, text="BOX SERIAL KEYBOARD", font=("Arial", 16, "bold")).pack(anchor="w")
        ttk.Label(main, text="Controle o BOX OS pelo cabo USB").pack(anchor="w", pady=(0, 12))

        connection = ttk.LabelFrame(main, text="Conexão USB / Serial", padding=10)
        connection.pack(fill="x")

        self.port_var = tk.StringVar()
        self.port_box = ttk.Combobox(connection, textvariable=self.port_var, state="readonly")
        self.port_box.pack(side="left", fill="x", expand=True)
        ttk.Button(connection, text="Atualizar", command=self.refresh_ports).pack(side="left", padx=5)
        self.connect_btn = ttk.Button(connection, text="Conectar", command=self.toggle_connection)
        self.connect_btn.pack(side="left")

        self.status = tk.StringVar(value="Desconectado")
        ttk.Label(main, textvariable=self.status).pack(anchor="w", pady=7)

        nav = ttk.LabelFrame(main, text="Navegação do BOX OS", padding=10)
        nav.pack(fill="x", pady=5)
        ttk.Button(nav, text="↑ CIMA", command=lambda: self.send_key("UP")).grid(row=0, column=1, padx=4, pady=4, sticky="ew")
        ttk.Button(nav, text="← ESQUERDA", command=lambda: self.send_key("LEFT")).grid(row=1, column=0, padx=4, pady=4, sticky="ew")
        ttk.Button(nav, text="CONFIRMAR", command=lambda: self.send_key("ENTER")).grid(row=1, column=1, padx=4, pady=4, sticky="ew")
        ttk.Button(nav, text="DIREITA →", command=lambda: self.send_key("RIGHT")).grid(row=1, column=2, padx=4, pady=4, sticky="ew")
        ttk.Button(nav, text="↓ BAIXO", command=lambda: self.send_key("DOWN")).grid(row=2, column=1, padx=4, pady=4, sticky="ew")
        ttk.Button(nav, text="VOLTAR", command=lambda: self.send_key("BACK")).grid(row=2, column=2, padx=4, pady=4, sticky="ew")
        for col in range(3):
            nav.columnconfigure(col, weight=1)

        typing = ttk.LabelFrame(main, text="Enviar texto para o teclado ativo do BOX OS", padding=10)
        typing.pack(fill="x", pady=5)
        self.text_entry = ttk.Entry(typing)
        self.text_entry.pack(fill="x", pady=(0, 7))
        self.text_entry.bind("<Return>", lambda _event: self.send_entry())
        buttons = ttk.Frame(typing)
        buttons.pack(fill="x")
        ttk.Button(buttons, text="Enviar texto", command=self.send_entry).pack(side="left")
        ttk.Button(buttons, text="Espaço", command=lambda: self.send_text(" ")).pack(side="left", padx=5)
        ttk.Button(buttons, text="Apagar caractere", command=lambda: self.send_key("BACKSPACE")).pack(side="left")

        keyboard = ttk.LabelFrame(main, text="Teclado rápido", padding=8)
        keyboard.pack(fill="both", expand=True, pady=5)
        rows = ["QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"]
        for row_index, letters in enumerate(rows):
            row_frame = ttk.Frame(keyboard)
            row_frame.pack(pady=3)
            for letter in letters:
                ttk.Button(row_frame, text=letter, width=4,
                           command=lambda char=letter: self.send_text(char)).pack(side="left", padx=2)
        ttk.Button(keyboard, text="ESPAÇO", command=lambda: self.send_text(" ")).pack(pady=5)

        self.log = tk.Text(main, height=4, state="disabled", wrap="word")
        self.log.pack(fill="x", pady=(5, 0))
        self.refresh_ports()
        self.root.protocol("WM_DELETE_WINDOW", self.close)
        self.root.after(250, self.poll_serial)

    def write_log(self, message):
        self.log.configure(state="normal")
        self.log.insert("end", message + "\n")
        self.log.see("end")
        self.log.configure(state="disabled")

    def refresh_ports(self):
        ports = [p.device for p in list_ports.comports()]
        self.port_box["values"] = ports
        if ports and self.port_var.get() not in ports:
            self.port_var.set(ports[0])
        elif not ports:
            self.port_var.set("")
        self.write_log("Portas encontradas: " + (", ".join(ports) if ports else "nenhuma"))

    def toggle_connection(self):
        if self.ser and self.ser.is_open:
            self.ser.close()
            self.ser = None
            self.connect_btn.configure(text="Conectar")
            self.status.set("Desconectado")
            self.write_log("Conexão encerrada.")
            return

        port = self.port_var.get()
        if not port:
            messagebox.showwarning("BOX Serial Keyboard", "Conecte o ESP32 e atualize as portas.")
            return
        try:
            self.ser = serial.Serial(port, BAUD, timeout=0)
            self.connect_btn.configure(text="Desconectar")
            self.status.set(f"Conectado: {port} — {BAUD} baud")
            self.write_log(f"Conectado em {port}.")
        except serial.SerialException as exc:
            self.ser = None
            messagebox.showerror("Erro de conexão", str(exc))

    def send_line(self, line):
        if not self.ser or not self.ser.is_open:
            self.status.set("Conecte o ESP32 primeiro.")
            return
        try:
            self.ser.write((line + "\n").encode("ascii", errors="replace"))
        except serial.SerialException as exc:
            self.status.set("Falha ao enviar: " + str(exc))

    def send_key(self, key):
        if key == "BACKSPACE":
            # O firmware interpreta DEL como apagar o último caractere.
            self.send_line("BOXKEY:BACKSPACE")
        else:
            self.send_line("BOXKEY:" + key)

    def send_text(self, value):
        value = value.replace("\\n", " ").replace("\\r", " ")
        if value:
            self.send_line("BOXTEXT:" + value)

    def send_entry(self):
        value = self.text_entry.get()
        if value:
            self.send_text(value)
            self.text_entry.delete(0, "end")

    def poll_serial(self):
        if self.ser and self.ser.is_open:
            try:
                waiting = self.ser.in_waiting
                if waiting:
                    data = self.ser.read(waiting).decode("utf-8", errors="replace").strip()
                    if data:
                        self.write_log("BOX OS: " + data)
            except serial.SerialException:
                self.status.set("Conexão serial perdida.")
        self.root.after(250, self.poll_serial)

    def close(self):
        if self.ser and self.ser.is_open:
            self.ser.close()
        self.root.destroy()


if __name__ == "__main__":
    window = tk.Tk()
    app = BoxSerialKeyboard(window)
    window.mainloop()
