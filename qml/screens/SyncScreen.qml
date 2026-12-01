import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        Label {
            text: qsTr("Sync & Build Mirror")
            font.pixelSize: 22
            font.bold: true
            color: themeManager.textPrimary
        }

        Rectangle {
            Layout.fillWidth: true
            height: 120
            radius: 8
            color: themeManager.cardBg
            border.color: themeManager.cardBorder

            GridLayout {
                anchors.fill: parent
                anchors.margins: 16
                columns: 3
                rowSpacing: 10
                columnSpacing: 12

                Label { text: qsTr("Manifests:"); color: themeManager.textSecondary }
                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideMiddle
                    text: dashboardViewModel.selectedFilesSummary
                    color: themeManager.textPrimary
                }
                RowLayout {
                    Layout.preferredWidth: 220
                    Layout.minimumWidth: 220
                    Layout.maximumWidth: 220
                    spacing: 8
                    Button {
                        Layout.fillWidth: true
                        text: qsTr("Add package.json")
                        enabled: !dashboardViewModel.isSyncing
                        onClicked: dashboardViewModel.browseManifestFiles()
                    }
                    Button {
                        Layout.preferredWidth: 64
                        text: qsTr("Clear")
                        enabled: !dashboardViewModel.isSyncing
                        onClicked: dashboardViewModel.clearSelectedManifests()
                    }
                }

                Label { text: qsTr("Output Dir:"); color: themeManager.textSecondary }
                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideMiddle
                    text: dashboardViewModel.outputDirectory
                    color: themeManager.textPrimary
                }
                RowLayout {
                    Layout.preferredWidth: 220
                    Layout.minimumWidth: 220
                    Layout.maximumWidth: 220
                    spacing: 8
                    Button {
                        Layout.fillWidth: true
                        text: qsTr("Browse")
                        enabled: !dashboardViewModel.isSyncing
                        onClicked: dashboardViewModel.browseOutputDirectory()
                    }
                    Button {
                        Layout.fillWidth: true
                        text: qsTr("Open")
                        onClicked: dashboardViewModel.openOutputDirectory()
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            Button {
                text: dashboardViewModel.isSyncing ? qsTr("Processing...") : qsTr("Start Sync & Build")
                enabled: !dashboardViewModel.isSyncing
                onClicked: dashboardViewModel.startSync()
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

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        Layout.fillWidth: true
                        text: dashboardViewModel.progressMessage
                        elide: Text.ElideRight
                        color: themeManager.textSecondary
                    }
                    Button {
                        text: qsTr("Copy Logs")
                        onClicked: dashboardViewModel.copyLogsToClipboard()
                    }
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