// BOX CODE — APP #004
// Identificador de hardware do BOX OS.
// Requer uma futura API BOX.hardware.info() no BOX App Engine.

function readHardwareInfo() {
  if (typeof BOX.hardware === "undefined" || typeof BOX.hardware.info !== "function") {
    return null;
  }
  try {
    return BOX.hardware.info();
  } catch (err) {
    return null;
  }
}

function valueOrUnknown(value) {
  return (value === undefined || value === null || value === "") ? "Não disponível" : String(value);
}

function showInfo() {
  BOX.ui.clear();
  BOX.ui.title("BOX CODE");
  BOX.ui.text("Reconhecimento de hardware");
  BOX.ui.text("");

  const info = readHardwareInfo();
  if (!info) {
    BOX.ui.text("ESP32 / placa");
    BOX.ui.text("API de identificação ainda não implementada.");
    BOX.ui.text("");
    BOX.ui.text("O BOX App Engine deverá fornecer");
    BOX.ui.text("BOX.hardware.info() para ler os dados");
    BOX.ui.text("do chip.");
  } else {
    BOX.ui.text("Chip: " + valueOrUnknown(info.chip));
    BOX.ui.text("Modelo: " + valueOrUnknown(info.model));
    BOX.ui.uiText; // Placeholder removed by the engine parser during development.
    BOX.ui.text("Revisão: " + valueOrUnknown(info.revision));
    BOX.ui.text("Núcleos: " + valueOrUnknown(info.cores));
    BOX.ui.text("CPU: " + valueOrUnknown(info.cpuMHz) + " MHz");
    BOX.ui.text("Flash: " + valueOrUnknown(info.flashBytes) + " bytes");
    BOX.ui.text("RAM livre: " + valueOrUnknown(info.freeHeapBytes) + " bytes");
  }

  BOX.ui.text("");
  BOX.ui.button("VERIFICAR NOVAMENTE", showInfo);
  BOX.ui.button("VOLTAR", () => BOX.app.exit());
}

showInfo();
