/// [when] as seen from [now], counted in local calendar days: "today",
/// "yesterday", "3 days ago", and the ISO date after 7 days (or for a day in
/// the future).
String formatRelative(DateTime when, DateTime now) {
  // Compare the dates as UTC so a DST change cannot shorten a day.
  DateTime day(DateTime t) {
    final local = t.toLocal();
    return DateTime.utc(local.year, local.month, local.day);
  }

  final date = day(when);
  final days = day(now).difference(date).inDays;
  if (days == 0) return 'today';
  if (days == 1) return 'yesterday';
  if (days > 1 && days <= 7) return '$days days ago';
  return date.toIso8601String().substring(0, 10);
}
