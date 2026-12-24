// SPDX-License-Identifier: GPL-3.0-or-later
#include "support/range_rig.hpp"
#include "support/recording_repository.hpp"
#include "viewmodel/error_counts_model.hpp"

#include <catch2/catch_test_macros.hpp>

#include <QSignalSpy>
#include <QStringList>
#include <memory>

using namespace ej;
using namespace ej::test;
using viewmodel::ErrorCountsModel;

namespace
{

/// "Wrong Response 3", one text for each row.
QStringList rows_of(const ErrorCountsModel& model)
{
    QStringList rows;
    for (int row = 0; row < model.rowCount(); ++row)
    {
        const QModelIndex index = model.index(row);
        rows.push_back(QStringLiteral("%1 %2").arg(model.data(index, ErrorCountsModel::NAME).toString(),
                                                   model.data(index, ErrorCountsModel::COUNT).toString()));
    }
    return rows;
}

struct Fixture : RangeRig
{
    Fixture()
    {
        add(2025, 11, 7, {"Timed Out", "Timed Out", "Timed Out", "Timed Out"});
        add(2026, 10, 31, {"Stopped Responding"});
        add(2026, 11, 1, {"Wrong Response", "Timed Out"});
        add(2026, 11, 7, {"Wrong Response", "Wrong Response"}, true);
        model = std::make_unique<ErrorCountsModel>(m_World.environment(), m_Gateway, m_Configuration);
    }

    std::unique_ptr<ErrorCountsModel> model;
};

} // namespace

TEST_CASE("The counts are of the range, with the open log, most frequent first", "[viewmodel][error_counts][unit]")
{
    Fixture fixture;
    ErrorCountsModel& model = *fixture.model;
    CHECK(model.total_text().isEmpty());
    model.refresh();
    CHECK(model.loading());
    fixture.m_Gateway.run_all();
    CHECK_FALSE(model.loading());

    // 1 to 7 November is seven days; 31 October is not one of them.
    CHECK(rows_of(model) == QStringList{"Wrong Response 3", "Timed Out 1"});
    CHECK(model.total_text() == QStringLiteral("4 errors"));
    CHECK(model.days_text() == QStringLiteral("1 to 7 Nov 2026, with today’s log"));
    CHECK(model.data(model.index(0), ErrorCountsModel::COLOUR_SLOT).toInt() > 0);

    model.set_range(1);
    fixture.m_Gateway.run_all();
    CHECK(rows_of(model) == QStringList{"Wrong Response 3", "Stopped Responding 1", "Timed Out 1"});
    CHECK(model.days_text() == QStringLiteral("9 Oct to 7 Nov 2026, with today’s log"));

    model.set_range(2);
    fixture.m_Gateway.run_all();
    CHECK(rows_of(model) == QStringList{"Timed Out 5", "Wrong Response 3", "Stopped Responding 1"});
    CHECK(model.total_text() == QStringLiteral("9 errors"));
    CHECK(model.days_text() == QStringLiteral("7 Nov 2025 to 7 Nov 2026, with today’s log"));

    QSignalSpy changed(&model, &ErrorCountsModel::rangeChanged);
    model.set_range(3);
    model.set_range(-1);
    CHECK(changed.count() == 0);
}

TEST_CASE("A count shows the name that the type has now", "[viewmodel][error_counts][unit]")
{
    Fixture fixture;
    Configuration configuration = sample_configuration();
    const auto type =
        std::ranges::find(configuration.m_ErrorTypes, RangeRig::type_named("Wrong Response"), &ErrorType::m_Id);
    REQUIRE(type != configuration.m_ErrorTypes.end());
    type->m_Name = "Incorrect Response";
    fixture.m_Configuration.set(configuration);
    fixture.model->refresh();
    fixture.m_Gateway.run_all();
    CHECK(rows_of(*fixture.model) == QStringList{"Incorrect Response 3", "Timed Out 1"});
}

TEST_CASE("A type that is not in the setup keeps the name in the log", "[viewmodel][error_counts][unit]")
{
    RangeRig rig;
    rig.add(2026, 11, 7, {"Removed Type"}, true);
    ErrorCountsModel model(rig.m_World.environment(), rig.m_Gateway, rig.m_Configuration);
    model.refresh();
    rig.m_Gateway.run_all();
    CHECK(rows_of(model) == QStringList{"Removed Type 1"});
    CHECK(model.total_text() == QStringLiteral("1 error"));
    CHECK(model.data(model.index(0), ErrorCountsModel::COLOUR_SLOT).toInt() == 0);
}

TEST_CASE("No logs is no errors", "[viewmodel][error_counts][unit]")
{
    RangeRig rig;
    ErrorCountsModel model(rig.m_World.environment(), rig.m_Gateway, rig.m_Configuration);
    model.set_range(2);
    rig.m_Gateway.run_all();
    CHECK(model.rowCount() == 0);
    CHECK(model.total_text() == QStringLiteral("0 errors"));
    CHECK(model.days_text() == QStringLiteral("7 Nov 2026"));
}

TEST_CASE("A newer range replaces a read that is under way", "[viewmodel][error_counts][unit]")
{
    Fixture fixture;
    ErrorCountsModel& model = *fixture.model;
    QSignalSpy counted(&model, &ErrorCountsModel::countsChanged);
    model.refresh();
    REQUIRE(fixture.m_Gateway.run_next()); // the list has arrived and the logs are being read
    model.set_range(2);
    fixture.m_Gateway.run_all();
    CHECK(counted.count() == 1);
    CHECK(model.total_text() == QStringLiteral("9 errors"));
}

TEST_CASE("A read that fails keeps the counts of the last one", "[viewmodel][error_counts][unit]")
{
    Fixture fixture;
    ErrorCountsModel& model = *fixture.model;
    model.refresh();
    fixture.m_Gateway.run_all();
    const QStringList before = rows_of(model);

    fixture.m_Storage.repository().fail_next(RepositoryOp::LIST_LOGS);
    model.refresh();
    fixture.m_Gateway.run_all();
    CHECK(model.failed());
    CHECK_FALSE(model.loading());

    fixture.m_Storage.repository().fail_next(RepositoryOp::LOAD_LOG);
    model.refresh();
    CHECK_FALSE(model.failed());
    fixture.m_Gateway.run_all();
    CHECK(model.failed());
    CHECK(rows_of(model) == before);

    model.refresh();
    fixture.m_Gateway.run_all();
    CHECK_FALSE(model.failed());
}
