import 'dart:convert';
import 'dart:io';

/// A `catalog_get` answer captured from a catalog built of test/testdata/bw.
Map<String, dynamic> fixture(String name) =>
    jsonDecode(File('test/fixtures/$name.json').readAsStringSync()) as Map<String, dynamic>;
