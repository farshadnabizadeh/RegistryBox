import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        Label {
            text: qsTr("Remote SFTP Deploy")
            font.pixelSize: 22
            font.bold: true
            color: themeManager.textPrimary
        }

        Rectangle {
            Layout.fillWidth: true
            height: 240
            radius: 8
            color: themeManager.cardBg
            border.color: themeManager.cardBorder

            GridLayout {
                anchors.fill: parent
                anchors.margins: 16
                columns: 2
                rowSpacing: 10
                columnSpacing: 12

                Label { text: qsTr("Host:"); color: themeManager.textSecondary }
                TextField {
                    Layout.fillWidth: true
                    text: dashboardViewModel.host
                    onTextEdited: dashboardViewModel.host = text
                }

                Label { text: qsTr("Port:"); color: themeManager.textSecondary }
                TextField {
                    Layout.fillWidth: true
                    text: dashboardViewModel.port.toString()
                    validator: IntValidator { bottom: 1; top: 65535 }
                    onTextEdited: dashboardViewModel.port = parseInt(text) || 22
                }

                Label { text: qsTr("Username:"); color: themeManager.textSecondary }
                TextField {
                    Layout.fillWidth: true
                    text: dashboardViewModel.username
                    onTextEdited: dashboardViewModel.username = text
                }

                Label { text: qsTr("Password:"); color: themeManager.textSecondary }
                TextField {
                    Layout.fillWidth: true
                    echoMode: TextInput.Password
                    text: dashboardViewModel.password
                    onTextEdited: dashboardViewModel.password = text
                }

                Label { text: qsTr("Remote Dir:"); color: themeManager.textSecondary }
                TextField {
                    Layout.fillWidth: true
                    text: dashboardViewModel.remoteDirectory
                    onTextEdited: dashboardViewModel.remoteDirectory = text
                }
            }
        }

        RowLayout {
            spacing: 12
            Button {
                text: qsTr("Test Connection")
                enabled: !dashboardViewModel.isSyncing
                onClicked: dashboardViewModel.testConnection()
            }
            Button {
                text: qsTr("Deploy to Remote")
                enabled: !dashboardViewModel.isSyncing
                onClicked: dashboardViewModel.startDeploy()
            }
        }

        Item { Layout.fillHeight: true }
    }
}
