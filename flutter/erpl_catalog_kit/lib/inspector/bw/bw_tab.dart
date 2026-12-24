import 'package:flutter/material.dart';

import '../../client/catalog_bw_models.dart';
import 'bw_card.dart';
import 'bw_infoobject_card.dart';

/// What the BW definition of an entity says, one card per block present.
class BwTab extends StatelessWidget {
  final BwDetails details;
  const BwTab({super.key, required this.details});

  @override
  Widget build(BuildContext context) {
    final infoObject = details.infoObject;
    final cards = <Widget>[
      if (infoObject != null) BwInfoObjectCard(info: infoObject),
    ];
    if (cards.isEmpty) {
      cards.add(BwCard(title: 'BW details', children: [
        Text('No view for these blocks yet: ${details.raw.keys.join(', ')}. '
            '`erpl-adt catalog get` shows them.'),
      ]));
    }
    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(crossAxisAlignment: CrossAxisAlignment.stretch, children: cards),
    );
  }
}
