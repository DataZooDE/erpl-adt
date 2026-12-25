-- One word of a field description, for every entity that has one.
SELECT entity_id, min(word) AS word FROM (
  SELECT entity_id, unnest(regexp_extract_all(description, '[A-Za-z]{6,}')) AS word
  FROM fields)
GROUP BY entity_id ORDER BY entity_id;
