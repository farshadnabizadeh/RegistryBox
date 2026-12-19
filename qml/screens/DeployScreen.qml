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

        // Upload Progress & General Logs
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

        // Failed Packages & Bottom Error Logs
        ScrollView {
            id: failedScroll
            Layout.fillWidth: true
            Layout.preferredHeight: Math.min(failedColumn.implicitHeight, 220)
            visible: failedColumn.implicitHeight > 0
            clip: true

            Column {
                id: failedColumn
                width: failedScroll.availableWidth
                spacing: 8

                Repeater {
                    model: packageListModel

                    delegate: Rectangle {
                        id: failedDeployCard
                        required property string name
                        required property string requestedVersion
                        required property string resolvedVersion
                        required property string status
                        required property string errorLog

                        readonly property string effectiveVersion:
                            resolvedVersion.length > 0 ? resolvedVersion : requestedVersion
                        readonly property string packageKey:
                            name + "@" + effectiveVersion
                        readonly property bool isThisRedeploying:
                            dashboardViewModel.redeployingPackageKey === packageKey

                        visible: status === "failed"
                        width: failedColumn.width
                        height: visible ? (failedCol.implicitHeight + 20) : 0
                        radius: 8
                        color: failedHeaderMouse.containsMouse
                               ? themeManager.surfaceMuted
                               : themeManager.cardBg
                        border.color: themeManager.accentWarning

                        ColumnLayout {
                            id: failedCol
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 10
                            spacing: 6

                            Item {
                                Layout.fillWidth: true
                                implicitHeight: failedHeader.implicitHeight

                                RowLayout {
                                    id: failedHeader
                                    anchors.fill: parent
                                    spacing: 8

                                    Label {
                                        Layout.fillWidth: true
                                        text: failedDeployCard.packageKey
                                        font.bold: true
                                        color: themeManager.textPrimary
                                    }

                                    Label {
                                        text: failedDeployCard.isThisRedeploying
                                              ? qsTr("re-deploying...")
                                              : qsTr("Failed · Click to Re-deploy")
                                        font.bold: true
                                        color: themeManager.accentWarning
                                    }
                                }

                                MouseArea {
                                    id: failedHeaderMouse
                                    anchors.fill: parent
                                    enabled: !dashboardViewModel.isSyncing
                                    hoverEnabled: true
                                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                    onClicked: {
                                        dashboardViewModel.redeployPackage(
                                            failedDeployCard.name,
                                            failedDeployCard.effectiveVersion
                                        )
                                    }
                                }
                            }

                            // Error Log Box at the Bottom of Failed Package
                            Rectangle {
                                Layout.fillWidth: true
                                visible: failedDeployCard.errorLog.length > 0
                                implicitHeight: deployErrorText.implicitHeight + 14
                                radius: 6
                                color: themeManager.terminalBg
                                border.color: themeManager.accentWarning

                                TextEdit {
                                    id: deployErrorText
                                    anchors.fill: parent
                                    anchors.margins: 7
                                    text: failedDeployCard.errorLog
                                    color: themeManager.accentWarning
                                    font.family: "Consolas"
                                    font.pixelSize: 11
                                    wrapMode: TextEdit.Wrap
                                    readOnly: true
                                    selectByMouse: true
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}