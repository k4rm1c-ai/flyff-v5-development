"""Read-only import catalog for staged Resource Studio content."""

from __future__ import annotations

import json
import tkinter as tk
from pathlib import Path
from tkinter import ttk


def load_catalog(path: Path) -> list[dict]:
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, list):
        raise ValueError("Import catalog must contain a list")
    required = {"canonical_key", "source_version", "source_symbol", "source_id", "import_state", "qa_state"}
    identities = set()
    keys = set()
    for row in data:
        if not isinstance(row, dict) or not required.issubset(row):
            raise ValueError("Import catalog contains an incomplete record")
        key = row["canonical_key"]
        identity = (row["source_version"], row["source_symbol"], row["source_id"])
        if not isinstance(key, str) or not key or key in keys or identity in identities:
            raise ValueError("Import catalog records need a unique name and donor identity")
        keys.add(key)
        identities.add(identity)
    return data


def open_catalog(parent: tk.Tk, path: Path) -> None:
    rows = load_catalog(path)
    win = tk.Toplevel(parent)
    win.title("Resource Studio | Import catalog")
    win.geometry("1120x660")
    query = tk.StringVar()
    ttk.Label(win, text="Staged imports", font=("Segoe UI", 15, "bold")).pack(anchor="w", padx=12, pady=(10, 0))
    ttk.Label(win, text="Read-only review. IDs marked provisional are not assigned to the game.").pack(anchor="w", padx=12)
    bar = ttk.Frame(win)
    bar.pack(fill="x", padx=12, pady=8)
    ttk.Label(bar, text="Search name, symbol, or version").pack(side="left")
    ttk.Entry(bar, textvariable=query, width=42).pack(side="left", padx=8)
    pane = ttk.Panedwindow(win, orient="vertical")
    pane.pack(fill="both", expand=True, padx=12, pady=(0, 12))
    top = ttk.Frame(pane)
    bottom = ttk.Frame(pane)
    pane.add(top, weight=2)
    pane.add(bottom, weight=3)
    columns = ("source", "source_id", "target_id", "import", "qa")
    tree = ttk.Treeview(top, columns=columns, show="tree headings", selectmode="browse")
    tree.heading("#0", text="Canonical name")
    tree.column("#0", width=330)
    for name, title, width in (("source", "Donor", 70), ("source_id", "Donor ID/Key", 110),
                                ("target_id", "Target ID (provisional)", 155),
                                ("import", "Import state", 180), ("qa", "QA state", 100)):
        tree.heading(name, text=title)
        tree.column(name, width=width)
    tree.pack(side="left", fill="both", expand=True)
    scrollbar = ttk.Scrollbar(top, orient="vertical", command=tree.yview)
    scrollbar.pack(side="right", fill="y")
    tree.configure(yscrollcommand=scrollbar.set)
    detail = tk.Text(bottom, wrap="none", state="disabled", font=("Consolas", 9))
    detail.pack(fill="both", expand=True)

    def show_detail(*_args):
        selected = tree.selection()
        record = rows[int(selected[0])] if selected else None
        detail.configure(state="normal")
        detail.delete("1.0", "end")
        if record:
            detail.insert("1.0", json.dumps(record, indent=2, ensure_ascii=False))
        detail.configure(state="disabled")

    def refresh(*_args):
        needle = query.get().strip().casefold()
        tree.delete(*tree.get_children())
        for index, row in enumerate(rows):
            haystack = " ".join(str(row.get(field, "")) for field in
                                ("canonical_key", "source_symbol", "source_version")).casefold()
            if needle in haystack:
                key = row["canonical_key"]
                tree.insert("", "end", iid=str(index), text=key,
                            values=(row["source_version"], row["source_id"],
                                    row.get("target_id_provisional", ""), row["import_state"], row["qa_state"]))
        show_detail()

    query.trace_add("write", refresh)
    tree.bind("<<TreeviewSelect>>", show_detail)
    refresh()
