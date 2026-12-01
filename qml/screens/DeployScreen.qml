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
            Layout.preferredHeight: formGrid.implicitHeight + 32
            radius: 8
            color: themeManager.cardBg
            border.color: themeManager.cardBorder

            GridLayout {
                id: formGrid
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
            Layout.fillWidth: true
            Layout.topMargin: 8
            spacing: 12

            Button {
                text: qsTr("Test Connection")
                enabled: !dashboardViewModel.isSyncing
                onClicked: dashboardViewModel.testConnection()
            }
            Button {
                text: dashboardViewModel.isSyncing ? qsTr("Deploying...") : qsTr("Deploy to Remote")
                enabled: !dashboardViewModel.isSyncing
                onClicked: dashboardViewModel.startDeploy()
            }

            ProgressBar {
                Layout.fillWidth: true
                from: 0
                to: 100
                value: dashboardViewModel.progressPercent
            }

            Label {
                text: Math.round(dashboardViewModel.progressPercent) + "%"
                color: themeManager.textSecondary
            }
        }

        // Inline Alert Banner
        Rectangle {
            visible: dashboardViewModel.deployStatusMessage.length > 0
            Layout.fillWidth: true
            Layout.preferredHeight: alertLabel.implicitHeight + 20
            radius: 8
            color: themeManager.surfaceMuted
            border.color: dashboardViewModel.deployStatusOk
                          ? themeManager.accentSuccess
                          : themeManager.accentWarning

            Label {
                id: alertLabel
                anchors.fill: parent
                anchors.margins: 10
                wrapMode: Text.WordWrap
                text: dashboardViewModel.deployStatusMessage
                font.bold: true
                color: dashboardViewModel.deployStatusOk
                       ? themeManager.accentSuccess
                       : themeManager.accentWarning
            }
        }

        // Upload Progress & Logs
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: 8
            color: themeManager.terminalBg
            border.color: themeManager.cardBorder

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                Label {
                    Layout.fillWidth: true
                    text: dashboardViewModel.progressMessage
                    elide: Text.ElideRight
                    color: themeManager.textSecondary
                }

                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    TextArea {
                        readOnly: true
                        text: dashboardViewModel.logText
                        color: themeManager.terminalText
                        font.family: "Consolas"
                        font.pixelSize: 12
                        background: null
                    }
                }
            }
        }
    }
}