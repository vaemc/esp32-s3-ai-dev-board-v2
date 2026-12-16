#!/usr/bin/env python3
"""Generate a modern, print-ready README.pdf from README.md."""

from __future__ import annotations

import re
import sys
from pathlib import Path

from fpdf import FPDF

ROOT = Path(__file__).resolve().parents[1]
MD_PATH = ROOT / "README.md"
PDF_PATH = ROOT / "README.pdf"
COVER_SUBTITLE = "接线 · 功能说明 · 合并固件 · ESP-IDF v6.1"
FOOTER_LEFT = "ESP32-S3 AI Dev Board"

# Prefer clean modern CJK sans; fall back gracefully.
FONT_REGULAR_CANDIDATES = [
    Path("/mnt/c/Windows/Fonts/Noto Sans SC (TrueType).otf"),
    Path("/mnt/c/Windows/Fonts/msyh.ttc"),
    Path("/mnt/c/Windows/Fonts/Deng.ttf"),
    Path("/mnt/c/Windows/Fonts/simhei.ttf"),
    Path("/usr/share/fonts/truetype/wqy/wqy-microhei.ttc"),
]
FONT_BOLD_CANDIDATES = [
    Path("/mnt/c/Windows/Fonts/Noto Sans SC Bold (TrueType).otf"),
    Path("/mnt/c/Windows/Fonts/Noto Sans SC Medium (TrueType).otf"),
    Path("/mnt/c/Windows/Fonts/msyhbd.ttc"),
    Path("/mnt/c/Windows/Fonts/Dengb.ttf"),
]
FONT_MONO_CANDIDATES = [
    Path("/mnt/c/Windows/Fonts/CascadiaMono.ttf"),
    Path("/mnt/c/Windows/Fonts/consola.ttf"),
]

# Modern product-doc palette: slate ink + restrained teal (eco/hardware)
C_INK = (17, 24, 39)  # near-black slate
C_TEXT = (31, 41, 55)
C_MUTED = (100, 116, 139)
C_FAINT = (148, 163, 184)
C_LINE = (226, 232, 240)
C_LINE_SOFT = (241, 245, 249)
C_SURFACE = (248, 250, 252)
C_CODE_BG = (248, 250, 252)
C_PRIMARY = (15, 118, 110)  # teal-600
C_PRIMARY_DARK = (19, 78, 74)  # teal-800
C_PRIMARY_SOFT = (204, 251, 241)  # teal-100
C_ACCENT = (13, 148, 136)  # teal-500
C_QUOTE_BG = (240, 253, 250)
C_TABLE_HEAD = (241, 245, 249)
C_TABLE_ALT = (248, 250, 252)
C_WHITE = (255, 255, 255)
C_COVER = (15, 23, 42)  # slate-900

BIN_ROW_COLORS = {
    "蓝色": ((239, 246, 255), (37, 99, 235)),
    "红色": ((254, 242, 242), (220, 38, 38)),
    "绿色": ((240, 253, 244), (22, 163, 74)),
    "灰色": ((243, 244, 246), (107, 114, 128)),
}

MARGIN_X = 18.0
MARGIN_TOP = 18.0
MARGIN_BOTTOM = 16.0


def first_existing(paths: list[Path]) -> Path | None:
    for p in paths:
        if p.exists():
            return p
    return None


def find_font_regular() -> Path:
    p = first_existing(FONT_REGULAR_CANDIDATES)
    if not p:
        raise SystemExit("No Chinese font found")
    return p


def strip_md_inline(s: str) -> str:
    s = re.sub(r"!\[[^\]]*\]\([^)]*\)", "", s)
    s = re.sub(r"\[([^\]]+)\]\([^)]*\)", r"\1", s)
    s = s.replace("**", "").replace("`", "")
    s = s.replace("\u2212", "-").replace("\u25ba", "->")
    s = s.replace("\u2194", "<->").replace("\u2192", "->").replace("\u2190", "<-")
    s = s.replace("·", " · ")
    return s.strip()


class DocPDF(FPDF):
    def __init__(self) -> None:
        super().__init__(format="A4", unit="mm")
        self.set_auto_page_break(auto=True, margin=MARGIN_BOTTOM + 6)
        self.set_margins(MARGIN_X, MARGIN_TOP + 4, MARGIN_X)
        # Do NOT use set_page_background(): fpdf2 skips emitting the fill color op when
        # Python-side fill already equals white, but a new page's PDF graphics state
        # resets to black — causing rare all-black pages (seen on page 9).

        regular = find_font_regular()
        self.add_font("CN", "", str(regular))
        bold = first_existing(FONT_BOLD_CANDIDATES)
        if bold:
            self.add_font("CN", "B", str(bold))
            self._has_bold = True
        else:
            self._has_bold = False

        mono = first_existing(FONT_MONO_CANDIDATES)
        if mono:
            self.add_font("Mono", "", str(mono))
            self._has_mono = True
        else:
            self._has_mono = False

        self._doc_title = "ESP32-S3 AI Dev Board"
        self._section_index = 0

    def set_font_cn(self, size: float, bold: bool = False) -> None:
        style = "B" if bold and self._has_bold else ""
        self.set_font("CN", style, size)

    def set_font_mono(self, size: float) -> None:
        if self._has_mono:
            self.set_font("Mono", "", size)
        else:
            self.set_font_cn(size)

    def _force_fill(self, rgb: tuple[int, int, int]) -> None:
        """Force writing a fill color even if Python state already matches."""
        self.fill_color = self.DEFAULT_FILL_COLOR
        self.set_fill_color(*rgb)

    def _paint_page_white(self) -> None:
        self._force_fill(C_WHITE)
        self.rect(0, 0, self.w, self.h, style="F")

    def header(self) -> None:
        # Always paint a real white page ground first (see _force_fill note).
        self._paint_page_white()
        if self.page_no() == 1:
            return
        # Light sticky header bar
        self._force_fill(C_SURFACE)
        self.rect(0, 0, self.w, 11, style="F")
        self.set_draw_color(*C_LINE)
        self.set_line_width(0.25)
        self.line(0, 11, self.w, 11)

        self.set_xy(MARGIN_X, 3.4)
        self.set_font_cn(8)
        self.set_text_color(*C_MUTED)
        self.cell(self.epw * 0.72, 4.2, self._doc_title, align="L")

        self.set_xy(MARGIN_X + self.epw * 0.72, 3.4)
        self.set_text_color(*C_FAINT)
        self.cell(self.epw * 0.28, 4.2, "使用说明", align="R")
        self.set_y(15)

    def footer(self) -> None:
        self.set_y(-12)
        self.set_draw_color(*C_LINE)
        self.set_line_width(0.2)
        self.line(MARGIN_X, self.get_y(), self.w - MARGIN_X, self.get_y())
        self.set_y(-9.5)
        self.set_font_cn(8)
        self.set_text_color(*C_FAINT)
        self.cell(self.epw * 0.5, 5, FOOTER_LEFT, align="L")
        self.cell(self.epw * 0.5, 5, f"{self.page_no()}", align="R")

    @property
    def content_w(self) -> float:
        return self.epw

    def ensure_space(self, h: float) -> None:
        if self.get_y() + h > self.h - self.b_margin:
            self.add_page()

    def _chip(self, x: float, y: float, label: str) -> float:
        self.set_font_cn(8)
        pad_x, pad_y = 2.6, 1.5
        tw = self.get_string_width(label)
        w, h = tw + pad_x * 2, 5.6
        self.set_fill_color(*C_PRIMARY_SOFT)
        self.set_draw_color(*C_PRIMARY_SOFT)
        self.rect(x, y, w, h, style="F")
        self.set_xy(x + pad_x, y + pad_y - 0.2)
        self.set_text_color(*C_PRIMARY_DARK)
        self.cell(tw, 3.6, label)
        return w + 2.4

    def draw_cover(self, title: str, subtitle: str) -> None:
        # Full-bleed dark cover band with teal accent edge
        self._force_fill(C_COVER)
        self.rect(0, 0, self.w, 58, style="F")
        self._force_fill(C_PRIMARY)
        self.rect(0, 58, self.w, 1.6, style="F")

        # Eyebrow
        self.set_xy(MARGIN_X, 12)
        self.set_font_cn(9)
        self.set_text_color(*C_PRIMARY_SOFT)
        self.cell(0, 5, "PRODUCT GUIDE  ·  HARDWARE + MCP")

        self.set_xy(MARGIN_X, 22)
        self.set_font_cn(19, bold=True)
        self.set_text_color(*C_WHITE)
        self.multi_cell(self.content_w, 8.2, title)

        self.set_xy(MARGIN_X, 44)
        self.set_font_cn(9.5)
        self.set_text_color(203, 213, 225)
        self.multi_cell(self.content_w, 5, subtitle)

        # Feature chips under cover
        y = 66
        x = MARGIN_X
        for label in ("ST7789", "语音 MCP", "WS2812", "电机", "舵机", "USB 摄像头", "ESP-IDF v6.1"):
            x += self._chip(x, y, label)
        self.set_y(78)

    def h1(self, text: str) -> None:
        if self.page_no() == 1 and self.get_y() < 80:
            return
        self.ensure_space(18)
        self.ln(4)
        self.set_font_cn(16, bold=True)
        self.set_text_color(*C_INK)
        self.set_x(MARGIN_X)
        self.multi_cell(self.content_w, 8, text)
        self.ln(1)

    def h2(self, text: str) -> None:
        self._section_index += 1
        self.ensure_space(18)
        self.ln(6)
        y = self.get_y()

        # Section index + accent bar (modern docs pattern)
        self.set_fill_color(*C_PRIMARY)
        self.rect(MARGIN_X, y + 1.2, 1.4, 7.2, style="F")

        self.set_xy(MARGIN_X + 4, y)
        self.set_font_cn(8)
        self.set_text_color(*C_PRIMARY)
        idx = f"{self._section_index:02d}"
        self.cell(8, 5, idx)

        self.set_xy(MARGIN_X + 12, y + 0.2)
        self.set_font_cn(12.5, bold=True)
        self.set_text_color(*C_INK)
        self.multi_cell(self.content_w - 12, 6.8, text)

        y2 = self.get_y() + 1.2
        self.set_draw_color(*C_LINE)
        self.set_line_width(0.3)
        self.line(MARGIN_X, y2, self.w - MARGIN_X, y2)
        self.set_y(y2 + 3.5)

    def h3(self, text: str) -> None:
        self.ensure_space(12)
        self.ln(3)
        self.set_font_cn(11, bold=True)
        self.set_text_color(*C_PRIMARY_DARK)
        self.set_x(MARGIN_X)
        self.multi_cell(self.content_w, 6.2, text)
        self.ln(1.5)

    def h4(self, text: str) -> None:
        self.ensure_space(10)
        self.ln(2)
        self.set_font_cn(10, bold=True)
        self.set_text_color(*C_TEXT)
        self.set_x(MARGIN_X)
        self.multi_cell(self.content_w, 5.6, text)
        self.ln(1)

    def para(self, text: str, size: float = 10, color=C_TEXT, indent: float = 0) -> None:
        if not text:
            self.ln(1.5)
            return
        self.ensure_space(8)
        self.set_font_cn(size)
        self.set_text_color(*color)
        self.set_x(MARGIN_X + indent)
        line_h = size * 0.52 + 1.7
        self.multi_cell(self.content_w - indent, line_h, text)
        self.ln(1.0)

    def bullet(self, text: str) -> None:
        self.ensure_space(8)
        x = MARGIN_X
        y = self.get_y()
        self.set_fill_color(*C_ACCENT)
        self.ellipse(x + 1.0, y + 2.4, 1.5, 1.5, style="F")
        self.set_xy(x + 5, y)
        self.set_font_cn(10)
        self.set_text_color(*C_TEXT)
        self.multi_cell(self.content_w - 5, 5.4, text)
        self.ln(0.6)

    def numbered(self, n: int, text: str) -> None:
        self.ensure_space(9)
        x = MARGIN_X
        y = self.get_y()
        # Circular index badge
        self.set_fill_color(*C_PRIMARY_SOFT)
        self.ellipse(x, y + 0.4, 5.2, 5.2, style="F")
        self.set_xy(x, y + 1.1)
        self.set_font_cn(8, bold=True)
        self.set_text_color(*C_PRIMARY_DARK)
        self.cell(5.2, 3.6, str(n), align="C")

        self.set_xy(x + 7, y)
        self.set_font_cn(10)
        self.set_text_color(*C_TEXT)
        self.multi_cell(self.content_w - 7, 5.4, text)
        self.ln(0.8)

    def quote(self, text: str) -> None:
        self.set_font_cn(9.5)
        usable = self.content_w - 10
        # Measure with multi_cell dry-run via split
        lines = self.multi_cell(usable, 5.0, text, dry_run=True, output="LINES")
        h = max(10.0, len(lines) * 5.0 + 7)
        self.ensure_space(h + 2)
        y = self.get_y()
        self.set_fill_color(*C_QUOTE_BG)
        self.rect(MARGIN_X, y, self.content_w, h, style="F")
        self.set_fill_color(*C_PRIMARY)
        self.rect(MARGIN_X, y, 1.6, h, style="F")
        self.set_xy(MARGIN_X + 5, y + 3.2)
        self.set_text_color(*C_PRIMARY_DARK)
        self.multi_cell(usable, 5.0, text)
        self.set_y(y + h + 3)

    def code_block(self, text: str) -> None:
        lines = text.split("\n") or [""]
        line_h = 4.4
        h = line_h * len(lines) + 8
        self.ensure_space(min(h, 40))
        if self.get_y() + h > self.h - self.b_margin:
            self.add_page()
        y = self.get_y()

        # Soft code surface + slim teal rail (product-doc style, no decorative chrome)
        self.set_fill_color(*C_CODE_BG)
        self.set_draw_color(*C_LINE)
        self.set_line_width(0.25)
        self.rect(MARGIN_X, y, self.content_w, h, style="DF")
        self.set_fill_color(*C_PRIMARY)
        self.rect(MARGIN_X, y, 1.5, h, style="F")

        self.set_xy(MARGIN_X + 5, y + 3.5)
        self.set_font_cn(8)
        self.set_text_color(51, 65, 85)
        self.multi_cell(self.content_w - 9, line_h, text)
        self.set_y(y + h + 3)

    def _measure_cell_lines(self, text: str, width: float, size: float, bold: bool = False) -> list[str]:
        """Return wrapped lines for a table cell using fpdf dry-run."""
        if not text:
            return [""]
        self.set_font_cn(size, bold=bold)
        usable = max(width - 3.6, 8.0)
        return self.multi_cell(usable, 4.0, text, dry_run=True, output="LINES") or [""]

    def _table_col_widths(self, rows: list[list[str]], cols: int) -> list[float]:
        """Allocate widths from content: prefer readable last/description columns."""
        weights = [0.0] * cols
        for ri, row in enumerate(rows):
            self.set_font_cn(8.5 if ri == 0 else 8, bold=(ri == 0))
            for ci, cell in enumerate(row):
                # CJK-aware: measured width + small bias for header labels
                w = self.get_string_width(cell) + (6.0 if ri == 0 else 2.0)
                # Cap single-cell influence so one long path doesn't starve others
                weights[ci] = max(weights[ci], min(w, self.content_w * 0.55))

        # Floor so narrow headers like「接排针」still get usable space
        weights = [max(w, 22.0) for w in weights]
        # Boost the widest content column a bit (usually「说明」)
        max_i = max(range(cols), key=lambda i: weights[i])
        weights[max_i] *= 1.15

        total = sum(weights) or 1.0
        return [self.content_w * (w / total) for w in weights]

    def table(self, rows: list[list[str]]) -> None:
        if not rows:
            return
        cols = max(len(r) for r in rows)
        for r in rows:
            while len(r) < cols:
                r.append("")

        col_ws = self._table_col_widths(rows, cols)
        line_h = 4.0
        pad_y = 2.2

        for ri, row in enumerate(rows):
            font_size = 8.5 if ri == 0 else 8.0
            bold = ri == 0
            wrapped: list[list[str]] = []
            max_h = 7.2
            for ci, cell in enumerate(row):
                lines = self._measure_cell_lines(cell, col_ws[ci], font_size, bold=bold)
                wrapped.append(lines)
                max_h = max(max_h, len(lines) * line_h + pad_y * 2)

            self.ensure_space(max_h + 1)
            y0 = self.get_y()
            x0 = MARGIN_X

            bin_tint = bin_mark = None
            if ri > 0:
                for key, (tint, mark) in BIN_ROW_COLORS.items():
                    if any(key in cell for cell in row):
                        bin_tint, bin_mark = tint, mark
                        break

            if ri == 0:
                fill, text_c = C_TABLE_HEAD, C_PRIMARY_DARK
            elif bin_tint:
                fill, text_c = bin_tint, C_TEXT
            elif ri % 2 == 0:
                fill, text_c = C_TABLE_ALT, C_TEXT
            else:
                fill, text_c = C_WHITE, C_TEXT

            # Draw backgrounds first so text never sits under the next row
            x = x0
            for ci in range(cols):
                cw = col_ws[ci]
                self._force_fill(fill)
                self.set_draw_color(*C_LINE)
                self.set_line_width(0.2)
                if ri == 0:
                    self.rect(x, y0, cw, max_h, style="F")
                else:
                    self.rect(x, y0, cw, max_h, style="DF")
                if ri > 0 and ci == 0 and bin_mark:
                    self._force_fill(bin_mark)
                    self.rect(x, y0, 1.4, max_h, style="F")
                x += cw

            if ri == 0:
                self.set_draw_color(*C_PRIMARY)
                self.set_line_width(0.55)
                self.line(x0, y0 + max_h, x0 + self.content_w, y0 + max_h)

            # Then draw text inside measured boxes (no overflow)
            x = x0
            for ci, lines in enumerate(wrapped):
                cw = col_ws[ci]
                self.set_xy(x + 2.0, y0 + pad_y)
                self.set_font_cn(font_size, bold=bold)
                self.set_text_color(*text_c)
                self.multi_cell(max(cw - 3.6, 8.0), line_h, "\n".join(lines))
                x += cw

            self.set_y(y0 + max_h)
        self.ln(3.5)


def parse_and_render(md_text: str, pdf: DocPDF) -> None:
    lines = md_text.splitlines()
    i = 0
    in_code = False
    code_buf: list[str] = []
    first_h1 = True

    while i < len(lines):
        raw = lines[i].rstrip("\n")

        if raw.startswith("```"):
            if not in_code:
                in_code = True
                code_buf = []
            else:
                in_code = False
                pdf.code_block("\n".join(code_buf) if code_buf else " ")
            i += 1
            continue

        if in_code:
            code_buf.append(raw)
            i += 1
            continue

        if not raw.strip():
            pdf.ln(1.2)
            i += 1
            continue

        if raw.startswith("# "):
            title = strip_md_inline(raw[2:])
            if first_h1:
                pdf.draw_cover(title, COVER_SUBTITLE)
                pdf._doc_title = title
                first_h1 = False
            else:
                pdf.h1(title)
            i += 1
            continue

        if raw.startswith("#### "):
            pdf.h4(strip_md_inline(raw[5:]))
            i += 1
            continue

        if raw.startswith("### "):
            pdf.h3(strip_md_inline(raw[4:]))
            i += 1
            continue

        if raw.startswith("## "):
            pdf.h2(strip_md_inline(raw[3:]))
            i += 1
            continue

        if raw.startswith("> "):
            parts = [strip_md_inline(raw[2:])]
            i += 1
            while i < len(lines) and lines[i].startswith("> "):
                parts.append(strip_md_inline(lines[i][2:]))
                i += 1
            pdf.quote(" ".join(p for p in parts if p))
            continue

        if raw.startswith("|") and "|" in raw[1:]:
            rows: list[list[str]] = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                cells = [c.strip() for c in lines[i].strip().strip("|").split("|")]
                if all(re.fullmatch(r":?-{3,}:?", c.replace(" ", "")) for c in cells):
                    i += 1
                    continue
                rows.append([strip_md_inline(c) for c in cells])
                i += 1
            pdf.table(rows)
            continue

        if re.match(r"^[-*] ", raw):
            pdf.bullet(strip_md_inline(raw[2:]))
            i += 1
            continue

        m = re.match(r"^(\d+)\. ", raw)
        if m:
            pdf.numbered(int(m.group(1)), strip_md_inline(raw[m.end() :]))
            i += 1
            continue

        if set(raw.strip()) <= {"-", "—", "–"} and len(raw.strip()) >= 3:
            pdf.ln(2)
            i += 1
            continue

        pdf.para(strip_md_inline(raw))
        i += 1


def main(argv: list[str] | None = None) -> int:
    import argparse
    global MD_PATH, PDF_PATH, COVER_SUBTITLE, FOOTER_LEFT

    ap = argparse.ArgumentParser(description="Generate README.pdf from Markdown")
    ap.add_argument("--md", type=Path, default=MD_PATH)
    ap.add_argument("--pdf", type=Path, default=None)
    ap.add_argument("--subtitle", default=COVER_SUBTITLE)
    ap.add_argument("--footer", default=FOOTER_LEFT)
    args = ap.parse_args(argv)

    MD_PATH = args.md.resolve()
    PDF_PATH = (args.pdf or MD_PATH.with_suffix(".pdf")).resolve()
    COVER_SUBTITLE = args.subtitle
    FOOTER_LEFT = args.footer

    md = MD_PATH.read_text(encoding="utf-8")
    pdf = DocPDF()
    pdf.add_page()
    parse_and_render(md, pdf)
    pdf.output(str(PDF_PATH))
    print(f"Wrote {PDF_PATH} ({pdf.page_no()} pages, {PDF_PATH.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
