import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    property int currentIndex: 0
    signal navigate(int index)

    Layout.preferredWidth: 250
    Layout.fillHeight: true
    color: themeManager.sidebar

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 10

        ColumnLayout {
            spacing: 2
            Label {
                text: qsTr("NPM Mirror")
                font.pixelSize: 20
                font.bold: true
                color: themeManager.textPrimary
            }
            Label {
                text: qsTr("C++20 • Qt6 Edition")
                font.pixelSize: 12
                color: themeManager.textMuted
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 32
            radius: 6
            color: themeManager.surfaceMuted
            Label {
                anchors.centerIn: parent
                text: qsTr("Brotli L6 + SQLite Cache")
                font.pixelSize: 11
                color: themeManager.textSecondary
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: themeManager.divider
        }

        Repeater {
            model: [
                { label: qsTr("Sync & Build"), idx: 0 },
                { label: qsTr("Remote Deploy"), idx: 1 },
                { label: qsTr("Package Cache"), idx: 2 }
            ]

            delegate: Button {
                required property var modelData
                Layout.fillWidth: true
                height: 40
                text: modelData.label
                flat: true
                onClicked: root.navigate(modelData.idx)

                background: Rectangle {
                    radius: 8
                    color: root.currentIndex === modelData.idx
                           ? themeManager.navActive : "transparent"
                }
                contentItem: Label {
                    text: parent.text
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: 12
                    color: root.currentIndex === modelData.idx
                           ? themeManager.accentPrimary : themeManager.textSecondary
                }
            }
        }

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.fillWidth: true
            height: 76
            radius: 8
            color: themeManager.surfaceMuted

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 4

                Label {
                    text: qsTr("Cache DB: %1 packages").arg(dashboardViewModel.cachedPackagesCount)
                    font.bold: true
                    font.pixelSize: 12
                    color: themeManager.textPrimary
                }

                Button {
                    Layout.fillWidth: true
                    text: themeManager.isDarkMode ? qsTr("Switch to Light") : qsTr("Switch to Dark")
                    onClicked: themeManager.toggleTheme()
                }
            }
        }
    }
}
