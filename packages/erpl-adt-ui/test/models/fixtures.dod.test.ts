// The recorded answers, read through the models, say what SQL says about the same catalog.
import { describe, expect, it } from 'vitest';

import { expected, replay } from '../support/replay';

describe('recorded payloads equal SQL', () => {
  it('stats', async () => {
    const want = expected('stats').stats[0];
    const stats = await replay('stats').stats();
    expect(stats).toMatchObject({
      entityCount: want.entity_count,
      fieldCount: want.field_count,
      edgeCount: want.edge_count,
      unresolvedEdgeCount: want.unresolved_edge_count,
      curatedEntityCount: want.curated_entity_count,
    });
  });

  it('sync runs', async () => {
    const runs = await replay('stats').syncStatus();
    expect(
      runs.map(({ id, status, added, changed, removed, unchanged }) => ({
        id,
        status,
        added,
        changed,
        removed,
        unchanged,
      })),
    ).toEqual(expected('stats').sync_runs);
  });

  it('search', async () => {
    const page = await replay('k1_models').search('0D_FC_PRICE');
    expect(page.hits[0]!.entity.id).toBe(expected('k1_models').price_id);
    expect(page.hits[0]!.entity.technicalName).toBe('0D_FC_PRICE');
  });

  it('entity and fields', async () => {
    const want = expected('k1_models');
    const entity = (await replay('k1_models').getEntity(want.adso_id))!;
    expect([
      {
        display_name: entity.displayName,
        domain: entity.domain,
        object_type: entity.objectType,
        technical_name: entity.technicalName,
        package_or_infoarea: entity.packageOrInfoarea,
      },
    ]).toEqual(want.entity);
    const fields = entity.fields
      .map((f) => ({ name: f.name, role: f.role, data_type: f.dataType }))
      .sort((a, b) => (a.name < b.name ? -1 : 1));
    expect(fields).toEqual(want.fields);
  });

  it('InfoObject details', async () => {
    const want = expected('k1_models');
    const iobj = (await replay('k1_models').getEntity(want.price_id))!.bw!.infoObject!;
    expect([
      {
        iobj_type: iobj.iobjType,
        aggregation: iobj.aggregation,
        exception_aggregation: iobj.exceptionAggregation,
        exception_ref_iobj: iobj.exceptionRefIobj,
        unit_iobj: iobj.unitIobj,
      },
    ]).toEqual(want.iobj);
  });

  it('object types, subtypes and drivers', async () => {
    const want = expected('k1_models');
    const transport = replay('k1_models');
    const types = await transport.objectTypes();
    expect(
      types
        .map((t) => ({ domain: t.domain, object_type: t.objectType, n: t.count }))
        .sort((a, b) => (a.object_type < b.object_type ? -1 : 1)),
    ).toEqual(want.types);
    const subtypes = await transport.objectSubtypes();
    expect(
      subtypes
        .map((t) => ({ object_type: t.objectType, object_subtype: t.objectSubtype, n: t.count }))
        .sort((a, b) =>
          a.object_type + a.object_subtype < b.object_type + b.object_subtype ? -1 : 1,
        ),
    ).toEqual(want.subtypes);
    expect(await transport.driverTree(want.price_id)).toEqual(want.drivers);
  });
});
