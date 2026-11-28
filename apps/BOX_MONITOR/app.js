// BOX MONITOR — APP #001
// Protótipo em JavaScript. API do BOX App Engine será definida depois.

function start() {
  BOX.ui.clear();
  BOX.ui.title("BOX MONITOR");
  BOX.ui.text("Monitor do sistema");
  BOX.ui.text("");
  BOX.ui.text("Tempo ligado: " + BOX.system.uptime());
  BOX.ui.text("Wi-Fi: " + BOX.network.wifiStatus());
  BOX.ui.text("Bluetooth: " + BOX.network.bluetoothStatus());
  BOX.ui.text("");
  BOX.ui.text("Pressione VOLTAR para sair.");
}

function update() {
  // O BOX App Engine chamará update quando houver atualização da tela.
}

start();
