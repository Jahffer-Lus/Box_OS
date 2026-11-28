// BOX TERMINAL — APP #002
// Terminal de comandos do BOX OS.
// A API do BOX App Engine e os comandos permitidos serão definidos depois.

function start() {
  BOX.ui.clear();
  BOX.ui.title("BOX TERMINAL");
  BOX.ui.text("Terminal do BOX OS");
  BOX.ui.text("Digite um comando:");
  BOX.ui.input("command", "");
}

function onCommand(command) {
  // O sistema interpretará comandos autorizados e retornará a resposta.
  BOX.terminal.execute(command);
}

start();
