// BOX CALCULATOR — APP #003
// Calculadora básica em JavaScript, preparada para o BOX App Engine.

let display = "0";
let firstValue = null;
let operator = null;
let waitingForSecond = false;

function start() {
  draw();
}

function press(value) {
  if (value === "C") {
    display = "0";
    firstValue = null;
    operator = null;
    waitingForSecond = false;
  } else if (["+", "-", "*", "/"].includes(value)) {
    firstValue = Number(display);
    operator = value;
    waitingForSecond = true;
  } else if (value === "=") {
    if (firstValue !== null && operator !== null) {
      const second = Number(display);
      let result;
      if (operator === "+") result = firstValue + second;
      if (operator === "-") result = firstValue - second;
      if (operator === "*") result = firstValue * second;
      if (operator === "/") result = second === 0 ? "Erro: divisão por zero" : firstValue / second;
      display = String(result);
      firstValue = null;
      operator = null;
      waitingForSecond = false;
    }
  } else if (value === ".") {
    if (!display.includes(".")) display += ".";
  } else {
    if (waitingForSecond || display === "0" || display.startsWith("Erro")) {
      display = value;
      waitingForSecond = false;
    } else {
      display += value;
    }
  }
  draw();
}

function draw() {
  BOX.ui.clear();
  BOX.ui.title("BOX CALCULATOR");
  BOX.ui.text(display);
  BOX.ui.button("7", () => press("7"));
  BOX.ui.button("8", () => press("8"));
  BOX.ui.button("9", () => press("9"));
  BOX.ui.button("/", () => press("/"));
  BOX.ui.button("4", () => press("4"));
  BOX.ui.button("5", () => press("5"));
  BOX.ui.button("6", () => press("6"));
  BOX.ui.button("*", () => press("*"));
  BOX.ui.button("1", () => press("1"));
  BOX.ui.button("2", () => press("2"));
  BOX.ui.button("3", () => press("3"));
  BOX.ui.button("-", () => press("-"));
  BOX.ui.button("0", () => press("0"));
  BOX.ui.button(".", () => press("."));
  BOX.ui.button("=", () => press("="));
  BOX.ui.button("+", () => press("+"));
  BOX.ui.button("C", () => press("C"));
}

start();
