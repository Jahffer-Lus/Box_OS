// BOX CALCULATOR — APP #003
// Calculadora do BOX OS 2.0.
// A interface BOX.ui será fornecida pelo BOX App Engine.

let display = "0";
let storedValue = null;
let currentOperator = null;
let replaceDisplay = false;
let errorState = false;

function start() {
  render();
}

function formatResult(value) {
  if (!Number.isFinite(value)) return "Erro";
  // Evita mostrar artefatos de precisão, como 0.30000000004.
  return String(Number(value.toPrecision(10)));
}

function clearAll() {
  display = "0";
  storedValue = null;
  currentOperator = null;
  replaceDisplay = false;
  errorState = false;
}

function inputDigit(digit) {
  if (errorState || replaceDisplay) {
    display = digit;
    replaceDisplay = false;
    errorState = false;
    return;
  }
  if (display === "0") display = digit;
  else if (display.replace("-", "").length < 12) display += digit;
}

function inputDecimal() {
  if (errorState || replaceDisplay) {
    display = "0.";
    replaceDisplay = false;
    errorState = false;
  } else if (!display.includes(".")) {
    display += ".";
  }
}

function toggleSign() {
  if (errorState) return;
  if (display !== "0") display = display.startsWith("-") ? display.slice(1) : "-" + display;
}

function chooseOperator(op) {
  if (errorState) return;
  const value = Number(display);
  if (storedValue !== null && currentOperator && !replaceDisplay) {
    const result = calculate(storedValue, value, currentOperator);
    if (result === null) {
      showError("Divisão por zero");
      return;
    }
    display = formatResult(result);
    storedValue = result;
  } else {
    storedValue = value;
  }
  currentOperator = op;
  replaceDisplay = true;
}

function calculate(a, b, op) {
  if (op === "+") return a + b;
  if (op === "-") return a - b;
  if (op === "*") return a * b;
  if (op === "/") return b === 0 ? null : a / b;
  return null;
}

function equals() {
  if (errorState || storedValue === null || currentOperator === null) return;
  const result = calculate(storedValue, Number(display), currentOperator);
  if (result === null) {
    showError("Divisão por zero");
    return;
  }
  display = formatResult(result);
  storedValue = null;
  currentOperator = null;
  replaceDisplay = true;
}

function showError(message) {
  display = message;
  storedValue = null;
  currentOperator = null;
  replaceDisplay = true;
  errorState = true;
}

function press(key) {
  if (key >= "0" && key <= "9" && key.length === 1) inputDigit(key);
  else if (key === ".") inputDecimal();
  else if (key === "+/-") toggleSign();
  else if (key === "C") clearAll();
  else if (key === "=") equals();
  else if (["+", "-", "*", "/"].includes(key)) chooseOperator(key);
  render();
}

function render() {
  BOX.ui.clear();
  BOX.ui.title("BOX CALCULATOR");
  BOX.ui.text(display);
  BOX.ui.text("");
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
  BOX.ui.button("C", () => press("C"));
  BOX.ui.button("0", () => press("0"));
  BOX.ui.button("+/-", () => press("+/-"));
  BOX.ui.button("+", () => press("+"));
  BOX.ui.button(".", () => press("."));
  BOX.ui.button("=", () => press("="));
}

start();
