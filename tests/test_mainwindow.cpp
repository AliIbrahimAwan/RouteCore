#include <doctest/doctest.h>
#include "MainWindow.h"
#include "MstPanel.h"
#include "PacketPanel.h"
#include "TopologyView.h"
#include <QAction>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>

namespace {
QPushButton* button(QWidget* parent, const QString& text) {
    for (auto* b : parent->findChildren<QPushButton*>())
        if (b->text() == text) return b;
    FAIL("Missing button " << text.toStdString());
    return nullptr;
}
}

TEST_CASE("Cabling actions share a benchmark until explicitly measured again") {
    MainWindow window;
    auto* panel = window.findChild<MstPanel*>();
    REQUIRE(panel);
    auto* table = panel->findChild<QTableWidget*>();
    REQUIRE(table);
    auto* fresh = button(panel, "Benchmark again");
    CHECK_FALSE(fresh->isEnabled());
    button(panel, "Run Prim")->click();
    REQUIRE(table->rowCount() == 1);
    const auto prim = table->item(0, 5)->text();
    CHECK_FALSE(prim.isEmpty());
    button(panel, "Run Kruskal")->click();
    REQUIRE(table->rowCount() == 2);
    const auto kruskal = table->item(1, 5)->text();
    button(panel, "Clear highlight")->click();
    button(panel, "Compare both")->click();
    button(panel, "Run Prim")->click();
    button(panel, "Run Kruskal")->click();
    REQUIRE(table->rowCount() == 2);
    CHECK(table->item(0, 5)->text() == prim);
    CHECK(table->item(1, 5)->text() == kruskal);
    CHECK(table->item(0, 1)->text() == table->item(1, 1)->text());
    REQUIRE(fresh->isEnabled());
    fresh->click();
    // Two real measurements can coincide on a low-resolution timer.
    CHECK(table->rowCount() == 2);
    CHECK(table->item(0, 5)->text().toDouble() >= 0);
}

TEST_CASE("Network overview and cabling results follow failures, restoration and canvas reset") {
    MainWindow window;
    auto* view = window.findChild<TopologyView*>();
    auto* panel = window.findChild<MstPanel*>();
    auto* overview = window.findChild<QLabel*>("networkOverview");
    REQUIRE(view);
    REQUIRE(panel);
    REQUIRE(overview);
    auto* table = panel->findChild<QTableWidget*>();
    REQUIRE(table);
    view->clearAll();
    CHECK_FALSE(panel->isEnabled());
    CHECK(overview->text().contains("Routers 0"));
    int a = view->addRouter(QPointF(0, 0));
    int b = view->addRouter(QPointF(300, 0));
    int link = view->addLink(a, b, {123, 100});
    REQUIRE(link != NO_ID);
    button(panel, "Compare both")->click();
    REQUIRE(table->rowCount() == 2);
    CHECK(table->item(0, 1)->text() == "123");
    view->setLinkState(link, LinkState::Failed);
    CHECK(overview->text().contains("Down 1"));
    CHECK(table->rowCount() == 0);
    button(panel, "Run Kruskal")->click();
    REQUIRE(table->rowCount() == 1);
    CHECK(table->item(0, 3)->text() == "2");
    CHECK(table->item(0, 1)->text() == "0");
    view->setLinkState(link, LinkState::Normal);
    CHECK(table->rowCount() == 0);
    CHECK(overview->text().contains("Down 0"));
    button(panel, "Run Prim")->click();
    REQUIRE(table->rowCount() == 1);
    CHECK(table->item(0, 1)->text() == "123");
}

TEST_CASE("Packet controls require distinct endpoints and available capacity") {
    PacketPanel panel;
    auto* send = button(&panel, "Send packets");
    CHECK_FALSE(send->isEnabled());
    panel.setDevices({{0, "PC1"}, {1, "PC2"}});
    CHECK(send->isEnabled());
    const auto boxes = panel.findChildren<QComboBox*>();
    REQUIRE(boxes.size() == 2);
    boxes[1]->setCurrentIndex(boxes[0]->currentIndex());
    CHECK_FALSE(send->isEnabled());
    boxes[1]->setCurrentIndex(1 - boxes[0]->currentIndex());
    SimulationStats full;
    full.scheduled = SimulationStats::maxActive;
    panel.setStats(full);
    CHECK_FALSE(send->isEnabled());
    panel.resetPlayback();
    CHECK(send->isEnabled());
}
