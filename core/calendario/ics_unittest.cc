#include "rumba/calendario/ics.h"

#include "base/time/time.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace rumba::calendario {
namespace {

base::Time Utc(int y, int m, int d, int h = 0, int mi = 0) {
  base::Time::Exploded e = {};
  e.year = y;
  e.month = m;
  e.day_of_month = d;
  e.hour = h;
  e.minute = mi;
  base::Time t;
  EXPECT_TRUE(base::Time::FromUTCExploded(e, &t));
  return t;
}

constexpr char kCabecera[] =
    "BEGIN:VCALENDAR\r\nVERSION:2.0\r\nX-WR-CALNAME:Trabajo\r\n";
constexpr char kPie[] = "END:VCALENDAR\r\n";

std::string Calendario(const std::string& eventos) {
  return kCabecera + eventos + kPie;
}

TEST(Ics, EventoConZonaYEnlaceDeMeet) {
  const std::string ics = Calendario(
      "BEGIN:VEVENT\r\n"
      "UID:1\r\n"
      "SUMMARY:Revisión\\, semanal\r\n"
      "DTSTART;TZID=Europe/Madrid:20261216T100000\r\n"
      "DTEND;TZID=Europe/Madrid:20261216T103000\r\n"
      "DESCRIPTION:Únete: https://meet.google.com/abc-defg-hij\\nGracias\r\n"
      "BEGIN:VALARM\r\nACTION:DISPLAY\r\nSUMMARY:no\r\nEND:VALARM\r\n"
      "END:VEVENT\r\n");
  auto eventos = LeerIcs(ics, Utc(2026, 12, 1), Utc(2027, 1, 1));
  ASSERT_EQ(1u, eventos.size());
  EXPECT_EQ("Revisión, semanal", eventos[0].titulo);
  EXPECT_EQ(Utc(2026, 12, 16, 9), eventos[0].inicio);  // Invierno: UTC+1.
  EXPECT_EQ(Utc(2026, 12, 16, 9, 30), eventos[0].fin);
  EXPECT_EQ("https://meet.google.com/abc-defg-hij", eventos[0].enlace);
  EXPECT_EQ("Trabajo", eventos[0].calendario);
}

TEST(Ics, ZonaDeWindowsComoOutlook) {
  const std::string ics = Calendario(
      "BEGIN:VEVENT\r\nUID:2\r\nSUMMARY:Equipo\r\n"
      "DTSTART;TZID=Romance Standard Time:20260701T100000\r\n"
      "DURATION:PT1H\r\n"
      "X-MICROSOFT-SKYPETEAMSMEETINGURL:https://teams.microsoft.com/l/"
      "meetup-join/19%3ameeting_x\r\n"
      "END:VEVENT\r\n");
  auto eventos = LeerIcs(ics, Utc(2026, 6, 1), Utc(2026, 8, 1));
  ASSERT_EQ(1u, eventos.size());
  EXPECT_EQ(Utc(2026, 7, 1, 8), eventos[0].inicio);  // Verano: UTC+2.
  EXPECT_EQ(Utc(2026, 7, 1, 9), eventos[0].fin);
  EXPECT_EQ("https://teams.microsoft.com/l/meetup-join/19%3ameeting_x",
            eventos[0].enlace);
}

TEST(Ics, LineasPlegadas) {
  const std::string ics = Calendario(
      "BEGIN:VEVENT\r\nUID:3\r\nSUMMARY:Una reunión con un\r\n  título "
      "largo\r\nDTSTART:20261216T080000Z\r\nEND:VEVENT\r\n");
  auto eventos = LeerIcs(ics, Utc(2026, 12, 1), Utc(2027, 1, 1));
  ASSERT_EQ(1u, eventos.size());
  EXPECT_EQ("Una reunión con un título largo", eventos[0].titulo);
}

TEST(Ics, SemanalConExcepcionYCambio) {
  // Lunes y miércoles a las 9 UTC desde el 7 de diciembre; el 9 no hay y el
  // 14 se mueve a las 11.
  const std::string ics = Calendario(
      "BEGIN:VEVENT\r\nUID:4\r\nSUMMARY:Daily\r\n"
      "DTSTART:20261207T090000Z\r\nDTEND:20261207T091500Z\r\n"
      "RRULE:FREQ=WEEKLY;BYDAY=MO,WE;COUNT=6\r\n"
      "EXDATE:20261209T090000Z\r\n"
      "END:VEVENT\r\n"
      "BEGIN:VEVENT\r\nUID:4\r\nSUMMARY:Daily (movida)\r\n"
      "RECURRENCE-ID:20261214T090000Z\r\n"
      "DTSTART:20261214T110000Z\r\nDTEND:20261214T111500Z\r\n"
      "END:VEVENT\r\n");
  auto eventos = LeerIcs(ics, Utc(2026, 12, 1), Utc(2027, 1, 1));
  // 7, (9 fuera), 14 movida, 16, 21, 23: seis repeticiones contando la
  // quitada.
  ASSERT_EQ(5u, eventos.size());
  EXPECT_EQ(Utc(2026, 12, 7, 9), eventos[0].inicio);
  EXPECT_EQ(Utc(2026, 12, 14, 11), eventos[1].inicio);
  EXPECT_EQ("Daily (movida)", eventos[1].titulo);
  EXPECT_EQ(Utc(2026, 12, 16, 9), eventos[2].inicio);
  EXPECT_EQ(Utc(2026, 12, 21, 9), eventos[3].inicio);
  EXPECT_EQ(Utc(2026, 12, 23, 9), eventos[4].inicio);
}

TEST(Ics, MensualElSegundoMartesYCancelado) {
  const std::string ics = Calendario(
      "BEGIN:VEVENT\r\nUID:5\r\nSUMMARY:Comité\r\n"
      "DTSTART:20260113T150000Z\r\n"
      "RRULE:FREQ=MONTHLY;BYDAY=2TU;UNTIL=20260430T000000Z\r\n"
      "END:VEVENT\r\n"
      "BEGIN:VEVENT\r\nUID:6\r\nSUMMARY:Anulada\r\nSTATUS:CANCELLED\r\n"
      "DTSTART:20260210T150000Z\r\nEND:VEVENT\r\n");
  auto eventos = LeerIcs(ics, Utc(2026, 1, 1), Utc(2027, 1, 1));
  ASSERT_EQ(4u, eventos.size());
  EXPECT_EQ(Utc(2026, 2, 10, 15), eventos[1].inicio);
  EXPECT_EQ(Utc(2026, 3, 10, 15), eventos[2].inicio);
  EXPECT_EQ(Utc(2026, 4, 14, 15), eventos[3].inicio);
}

TEST(Ics, TodoElDiaQueEmpezoAntes) {
  const std::string ics = Calendario(
      "BEGIN:VEVENT\r\nUID:7\r\nSUMMARY:Vacaciones\r\n"
      "DTSTART;VALUE=DATE:20261221\r\nDTEND;VALUE=DATE:20261228\r\n"
      "END:VEVENT\r\n");
  auto eventos = LeerIcs(ics, Utc(2026, 12, 24), Utc(2026, 12, 25));
  ASSERT_EQ(1u, eventos.size());
  EXPECT_TRUE(eventos[0].todo_el_dia);
}

TEST(Ics, EnlacesDeZoomYSinEnlace) {
  EXPECT_EQ("https://us02web.zoom.us/j/123456?pwd=abc",
            EnlaceDeReunion("Sala (https://us02web.zoom.us/j/123456?pwd=abc)."));
  EXPECT_EQ("", EnlaceDeReunion("Sala 3, segunda planta"));
}

TEST(Ics, TextoQueNoEsCalendario) {
  EXPECT_TRUE(LeerIcs("<html>hola</html>", Utc(2026, 1, 1), Utc(2027, 1, 1))
                  .empty());
}

}  // namespace
}  // namespace rumba::calendario
