import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Label {
                Layout.fillWidth: true
                text: qsTr("Package Cache")
                font.pixelSize: 22
                font.bold: true
                color: themeManager.textPrimary
            }

            Button {
                text: qsTr("Refresh")
                onClicked: dashboardViewModel.refreshCacheList()
            }

            Button {
                visible: !dashboardViewModel.isResetConfirming
                text: qsTr("Reset All")
                onClicked: dashboardViewModel.requestReset()
            }
            Button {
                visible: dashboardViewModel.isResetConfirming
                text: qsTr("Confirm Reset")
                onClicked: dashboardViewModel.confirmReset()
            }
            Button {
                visible: dashboardViewModel.isResetConfirming
                text: qsTr("Cancel")
                onClicked: dashboardViewModel.cancelReset()
            }
        }

        TextField {
            Layout.fillWidth: true
            placeholderText: qsTr("Search cached packages...")
            onTextChanged: packageListModel.setFilterQuery(text)
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 6
            model: packageListModel

            delegate: Rectangle {
                required property string name
                required property string resolvedVersion
                required property string status

                width: ListView.view.width
                height: 54
                radius: 8
                color: themeManager.cardBg
                border.color: themeManager.cardBorder

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    Label {
                        Layout.fillWidth: true
                        text: name + "@" + resolvedVersion
                        font.bold: true
                        color: themeManager.textPrimary
                    }
                    Label {
                        text: status
                        color: status === "completed"
                               ? themeManager.accentSuccess : themeManager.accentWarning
                    }
                }
            }
        }
    }
}
