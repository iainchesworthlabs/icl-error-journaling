import QtQuick
Window { width: 400; height: 300; visible: true; title: "Plain"
  Rectangle { width: 200; height: 100; color: "teal"; Accessible.role: Accessible.Button; Accessible.name: "Plain button"
    Text { text: "A text" } } }
