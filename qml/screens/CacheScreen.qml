import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    Component.onDestruction: packageListModel.setStatusFilter("all")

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

        // Search & Status Filter Bar
        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            TextField {
                Layout.fillWidth: true
                placeholderText: qsTr("Search cached packages...")
                onTextChanged: packageListModel.setFilterQuery(text)
            }

            ComboBox {
                id: statusFilterBox
                Layout.preferredWidth: 160
                model: [
                    { label: qsTr("All Statuses"), value: "all" },
                    { label: qsTr("Completed"),    value: "completed" },
                    { label: qsTr("Failed"),       value: "failed" },
                    { label: qsTr("Pending"),      value: "pending" },
                    { label: qsTr("Downloading"),  value: "downloading" },
                    { label: qsTr("Compressing"),  value: "compressing" }
                ]
                textRole: "label"
                valueRole: "value"
                onActivated: packageListModel.setStatusFilter(currentValue)
            }
        }

        ListView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: packageListModel

            delegate: Rectangle {
                id: packageCard
                required property string name
                required property string requestedVersion
                required property string resolvedVersion
                required property string status
                required property string errorLog

                readonly property bool isFailed: status === "failed"
                readonly property string effectiveVersion:
                    resolvedVersion.length > 0 ? resolvedVersion : requestedVersion
                readonly property string packageKey:
                    name + "@" + effectiveVersion
                readonly property bool isThisRedeploying:
                    dashboardViewModel.redeployingPackageKey === packageKey

                width: ListView.view.width
                height: cardColumn.implicitHeight + 24
                radius: 8
                color: (isFailed && headerMouseArea.containsMouse)
                       ? themeManager.surfaceMuted
                       : themeManager.cardBg
                border.color: isFailed ? themeManager.accentWarning : themeManager.cardBorder

                ColumnLayout {
                    id: cardColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 12
                    spacing: 8

                    // Header row (clickable when failed)
                    Item {
                        Layout.fillWidth: true
                        implicitHeight: headerRow.implicitHeight

                        RowLayout {
                            id: headerRow
                            anchors.fill: parent
                            spacing: 8

                            Label {
                                Layout.fillWidth: true
                                text: packageCard.packageKey
                                font.bold: true
                                color: themeManager.textPrimary
                            }

                            Label {
                                text: packageCard.isFailed
                                      ? (packageCard.isThisRedeploying
                                         ? qsTr("re-deploying...")
                                         : qsTr("failed · Click to Re-deploy"))
                                      : packageCard.status
                                font.bold: packageCard.isFailed
                                color: packageCard.status === "completed"
                                       ? themeManager.accentSuccess
                                       : themeManager.accentWarning
                            }
                        }

                        MouseArea {
                            id: headerMouseArea
                            anchors.fill: parent
                            enabled: packageCard.isFailed && !dashboardViewModel.isSyncing
                            hoverEnabled: true
                            cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                            onClicked: {
                                dashboardViewModel.redeployPackage(
                                    packageCard.name,
                                    packageCard.effectiveVersion
                                )
                            }
                        }
                    }

                    // Bottom Error Log Box for Failed Packages
                    Rectangle {
                        Layout.fillWidth: true
                        visible: packageCard.isFailed && packageCard.errorLog.length > 0
                        implicitHeight: errorText.implicitHeight + 16
                        radius: 6
                        color: themeManager.terminalBg
                        border.color: themeManager.accentWarning

                        TextEdit {
                            id: errorText
                            anchors.fill: parent
                            anchors.margins: 8
                            text: packageCard.errorLog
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