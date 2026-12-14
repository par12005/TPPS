<?php

/**
 * @file
 * Shows list of the synonyms per organism.
 */

/**
 * Menu callback. Shows list of the all synonyms per organism.
 *
 * URL: admin/reports/tpps/organism/synonym/list.
 *
 * @param bool $reset
 *   Flag is cache must be resetted. Default if FALSE.
 */
function tpps_report_organism_synonym_list($reset = FALSE) {
  $reset = isset($_GET['reset']) ? TRUE : $reset;
  $data = OrganismSynonym::get(NULL, $reset);
  $rows = [];
  foreach ($data as $primary_id => $synonym_list) {
    $rows[$primary_id] = [
      'primary_id' => $primary_id,
      'primary_name' => tpps_organism($primary_id)->name,
      'synonym_list' => $synonym_list,
    ];
  }
  // Output.
  $header = [
    ['data' => '#'],
    ['data' => t('Primary Organism Id'), 'field' => 'primary_id', 'sort' => 'asc'],
    ['data' => t('Primary Organism Name'), 'field' => 'primary_name'],
    ['data' => t('Synonym List')],
  ];
  return Report::print([
    'name' => 'organism_synonym_list',
    'header' => $header,
    'rows' => $rows,
    'pager' => 'none',
    'row_counter' => TRUE,
  ], $reset);
}

/**
 * Values formatter for tpps_report_organism_synonym_list().
 *
 * @param string $name
 *   Required. Field name.
 *   Machine table field name (column name) without table name and dot.
 * @param mixed $value
 *   Field value.
 * @param array $row
 *   Data of the whole table row with hidden fields.
 *   This data could be used to format other fields. For example,
 *   hidden field 'uid' or 'entity_id' could be used to build a link to
 *   user profile page.
 *
 * @return mixed
 *   Returns formatted value.
 *   Empty value will not be formatted and returned as is.
 */
function tpps_report_organism_synonym_list_formatter(string $name, $value, array &$row) {
  $formatted = is_array($value) ? $value : check_plain($value);
  if (empty($name) || empty($value)) {
    return $formatted;
  }
  $name = check_plain($name);
  switch ($name) {
    case 'primary_id':
      if (!empty($value)) {
        $formatted = l($formatted, 'admin/reports/db/chado.organism',
          ['query' => ['chado.organism.organism_id' => $formatted]]
        );
      }
      break;

    case 'synonym_list':
      $item_list = [];
      foreach ($formatted as $prop_id => $name) {
        $item_list[] = $name . ' [#' . $prop_id . ']';
      }
      $formatted = theme('item_list', ['items' => $item_list, 'type' => 'ol']);
      break;
  }
  return $formatted;
}
