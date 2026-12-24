import 'package:flutter_riverpod/flutter_riverpod.dart';

/// "Now" for relative dates and staleness; tests override it with a pinned time.
final nowProvider = Provider<DateTime Function()>((_) => DateTime.now);
