#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <meta name="color-scheme" content="light">
  <title>MFRC522 Inspector</title>
  <style>
    :root {
      color-scheme: light;
      font-family: system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
      color: #171717;
      background: #f4f4f4;
      font-synthesis: none;
      text-rendering: optimizeLegibility;
    }
    * { box-sizing: border-box; }
    [hidden] { display: none !important; }
    body { margin: 0; min-width: 320px; }
    header {
      background: #171717;
      color: #fff;
      padding: 1.15rem max(1rem, calc((100% - 1120px) / 2));
    }
    h1 { margin: 0; font-size: 1.3rem; letter-spacing: -.025em; }
    main { max-width: 1120px; margin: 0 auto; padding: 1rem; }
    .status, .card, .sector {
      background: #fff;
      border: 1px solid #dedede;
      border-radius: 10px;
    }
    .status {
      display: flex;
      flex-wrap: wrap;
      align-items: center;
      gap: .65rem 1rem;
      padding: .8rem 1rem;
      margin-bottom: 1rem;
      color: #404040;
      font-size: .9rem;
    }
    .status-item { display: inline-flex; gap: .35rem; align-items: center; }
    .status-item strong { color: #171717; }
    .pill, .sector-state, .trailer {
      display: inline-block;
      border: 1px solid #bdbdbd;
      border-radius: 999px;
      padding: .15rem .5rem;
      font-size: .72rem;
      font-weight: 700;
      letter-spacing: .04em;
    }
    .pill.ok, .sector-state { background: #f1f1f1; color: #171717; }
    .pill.error, .locked { background: #e8e8e8; color: #555; }
    .card { padding: 1rem; margin-bottom: 1rem; }
    .card-heading {
      display: flex;
      justify-content: space-between;
      align-items: center;
      gap: 1rem;
      margin-bottom: .85rem;
    }
    .card-actions { display: flex; flex-wrap: wrap; justify-content: flex-end; gap: .4rem; }
    h2 { margin: 0; font-size: 1.05rem; }
    h3 { margin: 0; font-size: .95rem; }
    button {
      border: 1px solid #171717;
      border-radius: 6px;
      background: #171717;
      color: #fff;
      padding: .45rem .8rem;
      font: inherit;
      font-size: .85rem;
      cursor: pointer;
    }
    button:hover { background: #444; }
    button:focus-visible { outline: 3px solid #888; outline-offset: 2px; }
    button:disabled { opacity: .55; cursor: not-allowed; }
    .waiting, .empty { color: #666; margin: .25rem 0; }
    .details {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
      gap: .8rem;
      margin: 0;
    }
    .details div { min-width: 0; }
    dt { color: #666; font-size: .75rem; margin-bottom: .2rem; }
    dd {
      margin: 0;
      overflow-wrap: anywhere;
      font-family: ui-monospace, SFMono-Regular, Consolas, monospace;
      font-size: .9rem;
    }
    #dump-list { display: grid; gap: .7rem; }
    .sector { overflow: hidden; }
    .sector-heading {
      display: flex;
      justify-content: space-between;
      align-items: center;
      flex-wrap: wrap;
      gap: .5rem;
      padding: .75rem .85rem;
      background: #f7f7f7;
      border-bottom: 1px solid #e5e5e5;
    }
    .sector-key { color: #555; font-size: .8rem; }
    .table-wrap { overflow-x: auto; }
    table { width: 100%; border-collapse: collapse; font-size: .82rem; }
    th, td { padding: .48rem .6rem; border-bottom: 1px solid #eee; text-align: left; }
    th { color: #666; font-size: .72rem; text-transform: uppercase; letter-spacing: .05em; }
    tbody tr:last-child td { border-bottom: 0; }
    td.block, td.hex, td.ascii { font-family: ui-monospace, SFMono-Regular, Consolas, monospace; }
    td.block { width: 4.5rem; white-space: nowrap; }
    td.hex { white-space: nowrap; }
    td.ascii { white-space: pre; }
    tr.trailer-row { background: #f3f3f3; }
    .trailer { margin-left: .35rem; color: #555; }
    .error-message { color: #444; font-size: .85rem; }
    @media (max-width: 540px) {
      header { padding: 1rem; }
      main { padding: .7rem; }
      .status { gap: .55rem .8rem; }
      th, td { padding: .45rem; }
      td.hex { font-size: .75rem; }
    }
  </style>
</head>
<body>
  <header><h1>MFRC522 Inspector</h1></header>
  <main>
    <section class="status" aria-label="Device status">
      <span class="status-item">RFID <strong id="rfid-status" class="pill">--</strong></span>
      <span class="status-item">Mode <strong id="mode">--</strong></span>
      <span class="status-item">IP <strong id="ip">--</strong></span>
      <span class="status-item">Uptime <strong id="uptime">--</strong></span>
      <span id="poll-error" class="error-message" role="status"></span>
    </section>

    <section class="card" aria-labelledby="card-title">
      <div class="card-heading">
        <h2 id="card-title">Card summary</h2>
        <div class="card-actions">
          <button id="export-json" type="button" disabled>Export JSON</button>
          <button id="export-csv" type="button" disabled>Export CSV</button>
          <button id="clear-button" type="button">Clear</button>
        </div>
      </div>
      <p id="waiting" class="waiting">Waiting for card...</p>
      <dl id="card-details" class="details" hidden>
        <div><dt>UID</dt><dd id="uid"></dd></div>
        <div><dt>Type</dt><dd id="type"></dd></div>
        <div><dt>SAK</dt><dd id="sak"></dd></div>
        <div><dt>ATQA</dt><dd id="atqa"></dd></div>
        <div><dt>Scan #</dt><dd id="scan-count"></dd></div>
        <div><dt>Scan age</dt><dd id="age"></dd></div>
      </dl>
    </section>

    <section class="card" aria-labelledby="dump-title">
      <div class="card-heading"><h2 id="dump-title">Memory dump</h2></div>
      <p id="dump-empty" class="empty">Waiting for card...</p>
      <div id="dump-list"></div>
    </section>
  </main>
  <script>
    "use strict";
    let lastRenderedScan = -1;
    let polling = false;
    let viewVersion = 0;
    let currentCard = null;
    let currentDump = null;

    function clearExportState() {
      currentCard = null;
      currentDump = null;
      document.getElementById("export-json").disabled = true;
      document.getElementById("export-csv").disabled = true;
    }

    function downloadBlob(content, type, extension) {
      const filenameUid = String(currentCard.uid || "unknown").replace(/[^a-zA-Z0-9_-]/g, "_");
      const filename = "mfrc522-" + filenameUid + "-scan" +
        String(currentCard.scanCount) + "." + extension;
      const blob = new Blob([content], { type: type });
      const url = URL.createObjectURL(blob);
      const link = document.createElement("a");
      link.href = url;
      link.download = filename;
      document.body.appendChild(link);
      link.click();
      link.remove();
      window.setTimeout(function () { URL.revokeObjectURL(url); }, 0);
    }

    function csvCell(value) {
      return '"' + String(value == null ? "" : value).replace(/"/g, '""') + '"';
    }

    function exportCsv() {
      const rows = [["uid", "sector", "unlocked", "keyType", "key", "block", "ok", "hex", "ascii"]];
      const sectors = new Map((currentDump.sectors || []).map(function (sector) {
        return [Number(sector.sector), sector];
      }));

      for (let number = 0; number < 16; number++) {
        const sector = sectors.get(number);
        if (!sector || !sector.unlocked) {
          rows.push([currentCard.uid, number, false, "", "", "", "", "", ""]);
          continue;
        }
        (sector.blocks || []).forEach(function (block) {
          rows.push([
            currentCard.uid,
            number,
            true,
            sector.keyType || "",
            sector.key || "",
            "B" + String(block.addr).padStart(2, "0"),
            Boolean(block.ok),
            block.ok ? (block.hex || "") : "[READ FAILED]",
            block.ok ? (block.ascii || "") : "[READ FAILED]"
          ]);
        });
      }

      const content = rows.map(function (row) {
        return row.map(csvCell).join(",");
      }).join("\r\n");
      downloadBlob(content, "text/csv;charset=utf-8", "csv");
    }

    async function getJson(path) {
      const response = await fetch(path, { cache: "no-store" });
      if (!response.ok) throw new Error(path + " returned HTTP " + response.status);
      return response.json();
    }

    function renderDump(dump) {
      const list = document.getElementById("dump-list");
      list.replaceChildren();
      const sectors = new Map((dump.sectors || []).map(function (sector) {
        return [Number(sector.sector), sector];
      }));

      for (let number = 0; number < 16; number++) {
        const sector = sectors.get(number);
        const section = document.createElement("section");
        section.className = "sector";

        const heading = document.createElement("div");
        heading.className = "sector-heading";
        const title = document.createElement("h3");
        title.textContent = "Sector " + String(number).padStart(2, "0");
        heading.appendChild(title);

        const state = document.createElement("span");
        const unlocked = Boolean(sector && sector.unlocked);
        state.className = "sector-state" + (unlocked ? "" : " locked");
        state.textContent = unlocked ? "UNLOCKED" : "LOCKED";
        heading.appendChild(state);
        if (unlocked) {
          const key = document.createElement("span");
          key.className = "sector-key";
          key.textContent = "Key " + (sector.keyType || "?") + ": " + (sector.key || "");
          heading.appendChild(key);
        }
        section.appendChild(heading);

        if (unlocked) {
          const wrap = document.createElement("div");
          wrap.className = "table-wrap";
          const table = document.createElement("table");
          const thead = document.createElement("thead");
          const headerRow = document.createElement("tr");
          ["Block", "HEX", "ASCII"].forEach(function (label) {
            const cell = document.createElement("th");
            cell.textContent = label;
            headerRow.appendChild(cell);
          });
          thead.appendChild(headerRow);
          table.appendChild(thead);

          const body = document.createElement("tbody");
          (sector.blocks || []).forEach(function (block) {
            const row = document.createElement("tr");
            const addr = Number(block.addr);
            const isTrailer = addr % 4 === 3;
            if (isTrailer) row.className = "trailer-row";
            const blockCell = document.createElement("td");
            blockCell.className = "block";
            blockCell.textContent = "B" + String(addr).padStart(2, "0");
            if (isTrailer) {
              const badge = document.createElement("span");
              badge.className = "trailer";
              badge.textContent = "TRAILER";
              blockCell.appendChild(badge);
            }
            row.appendChild(blockCell);

            const hexCell = document.createElement("td");
            hexCell.className = "hex";
            const asciiCell = document.createElement("td");
            asciiCell.className = "ascii";
            if (block.ok) {
              hexCell.textContent = block.hex || "";
              asciiCell.textContent = block.ascii || "";
            } else {
              hexCell.textContent = "[READ FAILED]";
              asciiCell.textContent = "[READ FAILED]";
            }
            row.appendChild(hexCell);
            row.appendChild(asciiCell);
            body.appendChild(row);
          });
          table.appendChild(body);
          wrap.appendChild(table);
          section.appendChild(wrap);
        }
        list.appendChild(section);
      }
    }

    function clearCardView() {
      document.getElementById("card-details").hidden = true;
      document.getElementById("waiting").hidden = false;
      document.getElementById("dump-list").replaceChildren();
      document.getElementById("dump-empty").textContent = "Waiting for card...";
      document.getElementById("dump-empty").hidden = false;
      lastRenderedScan = -1;
      clearExportState();
    }

    async function poll() {
      if (polling) return;
      polling = true;
      const renderVersion = viewVersion;
      const error = document.getElementById("poll-error");
      error.textContent = "";
      try {
        const status = await getJson("/api/status");
        const card = await getJson("/api/card");
        if (renderVersion !== viewVersion) return;
        const rfid = document.getElementById("rfid-status");
        rfid.textContent = status.rfidReady ? "OK" : "ERROR";
        rfid.className = "pill " + (status.rfidReady ? "ok" : "error");
        document.getElementById("mode").textContent = status.mode || "--";
        document.getElementById("ip").textContent = status.ip || "--";
        document.getElementById("uptime").textContent =
          Math.floor(Number(status.uptimeMs || 0) / 1000) + " s";

        if (!card.hasCard) {
          clearCardView();
          return;
        }

        document.getElementById("waiting").hidden = true;
        document.getElementById("card-details").hidden = false;
        document.getElementById("uid").textContent = card.uid || "";
        document.getElementById("type").textContent = card.type || "";
        document.getElementById("sak").textContent = card.sak || "";
        document.getElementById("atqa").textContent = card.atqa || "";
        document.getElementById("scan-count").textContent = String(card.scanCount);
        document.getElementById("age").textContent =
          (Number(card.ageMs || 0) / 1000).toFixed(1) + " s";

        if (card.hasDump && card.scanCount !== lastRenderedScan) {
          clearExportState();
          document.getElementById("dump-list").replaceChildren();
          document.getElementById("dump-empty").textContent = "Loading dump...";
          document.getElementById("dump-empty").hidden = false;
          const dump = await getJson("/api/dump");
          if (renderVersion !== viewVersion) return;
          if (!dump.hasDump || Number(dump.scanCount) !== Number(card.scanCount)) return;
          renderDump(dump);
          document.getElementById("dump-empty").hidden = true;
          lastRenderedScan = Number(card.scanCount);
          currentCard = card;
          currentDump = dump;
          document.getElementById("export-json").disabled = false;
          document.getElementById("export-csv").disabled = false;
        } else if (!card.hasDump) {
          clearExportState();
          document.getElementById("dump-list").replaceChildren();
          document.getElementById("dump-empty").textContent = "Dump unavailable for this card.";
          document.getElementById("dump-empty").hidden = false;
        }
      } catch (requestError) {
        error.textContent = "Update failed: " + requestError.message;
      } finally {
        polling = false;
      }
    }

    document.getElementById("clear-button").addEventListener("click", async function () {
      const button = this;
      button.disabled = true;
      try {
        const response = await fetch("/api/clear", { method: "POST" });
        if (!response.ok) throw new Error("/api/clear returned HTTP " + response.status);
        viewVersion++;
        clearCardView();
        document.getElementById("poll-error").textContent = "";
      } catch (requestError) {
        document.getElementById("poll-error").textContent = "Clear failed: " + requestError.message;
      } finally {
        button.disabled = false;
      }
    });

    document.getElementById("export-json").addEventListener("click", function () {
      if (!currentCard || !currentDump) return;
      const content = JSON.stringify({
        exportedAt: new Date().toISOString(),
        card: currentCard,
        dump: currentDump
      }, null, 2);
      downloadBlob(content, "application/json", "json");
    });

    document.getElementById("export-csv").addEventListener("click", function () {
      if (currentCard && currentDump) exportCsv();
    });

    poll();
    window.setInterval(poll, 2000);
  </script>
</body>
</html>)rawliteral";