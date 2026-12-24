-- How many edges point at and leave $id: what paging through a lens must add up to.
SELECT count(*) FILTER (WHERE to_id = $id) AS used_by,
       count(*) FILTER (WHERE from_id = $id) AS depends_on
FROM edges;
