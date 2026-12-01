import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "components"
import "screens"

ApplicationWindow {
    width: 1200
    height: 780
    minimumWidth: 1000
    minimumHeight: 680
    visible: true
    title: qsTr("NPM Offline Mirror & Brotli Deployer")
    color: themeManager.bg

    Component.onCompleted: {
        x = Math.round((Screen.desktopAvailableWidth - width) / 2)
        y = Math.round((Screen.desktopAvailableHeight - height) / 2)
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            id: sidebar
            currentIndex: stack.currentIndex
            onNavigate: function(idx) {
                stack.currentIndex = idx
                if (idx === 2) {
                    dashboardViewModel.refreshCacheList()
                }
            }
        }

        StackLayout {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: 0

            SyncScreen {}
            DeployScreen {}
            CacheScreen {}
        }
    }
}