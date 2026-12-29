import QtQuick
import QtQuick.Controls.Basic
Window { width: 400; height: 300; visible: true; title: "Menu"
  Item { anchors.fill: parent
  MenuBar { Menu { title: "File"; MenuItem { text: "One" } } }
  Rectangle { width: 200; height: 100; color: "teal"; Accessible.role: Accessible.Button; Accessible.name: "Plain button" } } }
