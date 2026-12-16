<?php

/**
 * @file
 * Shows list of all the organisms in db table 'chado.organism'.
 */

/**
 * Menu callback. Shows list of all organisms.
 */
function tpps_report_organism_taxonomy() {
  $report_name = 'organism_taxonomy';
  $reset = isset($_GET['reset']) ? TRUE : ($reset ?? FALSE);
  $query = db_select(Organism::TABLE, 'co');
  // Join once for NCBI.
  $query->leftJoin(
    'public.' . OrganismTaxonomy::TABLE,
    'ot_ncbi',
    "ot_ncbi.organism_id = co.organism_id AND ot_ncbi.source = 'ncbi'"
  );
  // Join a second time for GBIF.
  $query->leftJoin(
    'public.' . OrganismTaxonomy::TABLE,
    'ot_gbif',
    "ot_gbif.organism_id = co.organism_id AND ot_gbif.source = 'gbif'"
  );

  $query->fields('co', [
    'organism_id',
    'genus',
    'species',
    'type_id',
    'infraspecific_name',
  ]);

  // Use addField() with explicit aliases so the two taxonomy_id columns
  // remain distinct in the fetched result object.
  $query->addField('ot_ncbi', 'taxonomy_id', 'ncbi_taxonomy_id');
  $query->addField('ot_gbif', 'taxonomy_id', 'gbif_taxonomy_id');

  // Header.
  $header = [
    ['data' => t('Organism Id'), 'field' => 'co.organism_id'],
    ['data' => t('Genus'), 'field' => 'co.genus'],
    ['data' => t('Species'), 'field' => 'co.species'],
    ['data' => t('Infraspecific Rank'), 'field' => 'co.type_id'],
    ['data' => t('Infraspecific Name'), 'field' => 'co.infraspecific_name'],
    ['data' => t('NCBI Taxonomy Id'), 'field' => 'ot_ncbi.taxonomy_id'],
    ['data' => t('GBIF Taxonomy Id'), 'field' => 'ot_gbif.taxonomy_id'],
  ];

  return Report::print([
    'name' => $report_name,
    'header' => $header,
    'query' => $query,
    'pager' => 'none',
  ], $reset);
}

/**
 * Values formatter for tpps_report_organism_taxonomy().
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
function tpps_report_organism_taxonomy_formatter(string $name, $value, array &$row) {
  $formatted = check_plain($value);
  $name = check_plain($name);
  $left_arrow = '<--';
  $url_query = (array) drupal_get_query_parameters();

  $primary_id = [
    'ncbi' => StateList::get(
      NcbiTaxonomy::ACCEPTED_SYNONYM_LIST,
      $row['organism_id']
    ),
    'gbif' => StateList::get(
      GbifSpeciesApi::ACCEPTED_SYNONYM_LIST,
      $row['organism_id']
    ),
  ];

  switch ($name) {
    case 'organism_id':
      if (!empty($value)) {
        $formatted = '<div id="' . $formatted . '"></div>'
          . l(
            $formatted,
            request_path(),
            ['query' => ['filter' => 'below', 'co__organism_id' => $formatted]]
          );
      }
      break;

    case 'type_id':
      if (!empty($formatted)) {
        $formatted = InfraspecificRank::getName($formatted);
      }
      break;

    case 'infraspecific_name':
      if (!empty($formatted)) {
        if (!empty($row['type_id'])) {
          // Get rank name.
          $pattern = '/' . InfraspecificRank::getRegex($row['type_id']) . '\s/';
          // Replace rank abbreviation in rank name.
          $formatted = trim(preg_replace($pattern, '', $formatted));
        }
        else {
          // Empty 'type_id' but 'name' could have rank.
          // Let's just leave it for now.
        }
      }
      break;

    case 'gbif_taxonomy_id':
      $formatted = tpps_report_organism_taxonomy_id_formatter([
        'source' => 'gbif',
        'primary_id' => $primary_id['gbif'],
        'formatted' => $formatted,
        'row' => $row,
        'url_query' => $url_query,
      ]);
      break;

    case 'ncbi_taxonomy_id':
      $formatted = tpps_report_organism_taxonomy_id_formatter([
        'source' => 'ncbi',
        'primary_id' => $primary_id['ncbi'],
        'formatted' => $formatted,
        'row' => $row,
        'url_query' => $url_query,
      ]);
      break;

  }

  // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
  // Color.
  $list = [
    'ncbi' => StateList::getList(NcbiTaxonomy::ACCEPTED_SYNONYM_LIST),
    'gbif' => StateList::getList(GbifSpeciesApi::ACCEPTED_SYNONYM_LIST),
  ];
  switch ($name) {
    case 'organism_id':
      if (!empty($formatted)) {
        $synonym_list['ncbi'] = array_search($value, $list['ncbi']);
        $synonym_list['gbif'] = array_search($value, $list['gbif']);

        $synonym_list = array_filter($synonym_list);
        $link_title = [];
        if (!empty($synonym_list)) {
          $items = [];
          foreach ($synonym_list as $source => $synonym_id) {
            //$items[$source] = l($synonym_id, 'admin/reports/db/chado.organism', [
            //  'attributes' => ['title' => 'Synonym (by NCBI)'],
            //  'query' => ['chado.organism.organism_id' => $synonym_id],
            //]);

            if (isset($url_query['filter'])) {
              $params = ['query' => $url_query];
              $params['query']['co__organism_id'] = $synonym_id;
              $path = current_path();
            }
            else {
              $params = ['fragment' => $synonym_id, 'external' => TRUE];
              $path = '';
            }
            $link_title[] = strtoupper($source);
            $params['attributes']['title'] = implode(', ', array_filter($link_title));
            $items[$synonym_id] = l($synonym_id, $path, $params);
          }
          $formatted = '<span title="Primary name">' . $formatted
            . '</span>&nbsp;(' . $left_arrow . '&nbsp;' . implode(',&nbsp;', $items) . ')';
        }
      }
      break;

    case 'genus':
    case 'species':
    case 'infraspecific_name':
    case 'type_id':
      $title = $color = '';
      if (!empty($row['ncbi_taxonomy_id'])) {
        $title = (string) t('NCBI primary name');
        $color = 'green';
      }
      elseif (
        $primary_id['ncbi'] || ($primary_id['gbif'] && $primary_id['ncbi'])
      ) {
        $title = (string) t('NCBI synonym name');
        $color = 'blue';
      }
      elseif (empty($row['gbif_taxonomy_id']) && !$primary_id['gbif']) {
        $title = (string) t('Not found');
        $color = 'red';
      }
      $formatted = '<span style="color:' . $color . '" title="' . $title . '">'
        . $formatted . '</span>';
      break;
  }
  return $formatted;
}



/**
 * Formatter for the taxonomy id column.
 *
 * @param array $data
 *   Data for formatter. Keys:
 *   - 'source' string Taxonomy id source: 'ncbi' or 'gbif'.
 *   - 'primary_id' int Primary organism Id (if any).
 *   - 'formatted' mixed Currentl cell's value.
 *   - 'row' array Currently formatting row.
 *   - 'url_query' array Params from the URL.
 *
 * @return string
 *   Returns formatted value.
 */
function tpps_report_organism_taxonomy_id_formatter(array $data) {
    // Get class name by $source.
  $output = '';
  $right_arrow = '-->';

  if (!empty($data['formatted'])) {
    // Taxonomy id.
    if (!empty($class_name = OrganismTaxonomy::getSourceClassName($data['source']))) {
      $output = '<em>' . l(
        $data['formatted'],
        $class_name::getUrl($data['row'][$data['source'] . '_taxonomy_id'])
      ) . '</em>';
    }
    else {
      $output = check_plain($data['formatted']);
    }
  }
  else {
    // No taxonomy id. Let's check for synonyms.
    if (!empty($data['primary_id'])) {
      $primary_organism = new Organism($data['primary_id']);
      if (isset($data['url_query']['filter'])) {
        $params = ['query' => $data['url_query']];
        $params['query']['co__organism_id'] = $primary_organism->id;
        $path = current_path();
      }
      else {
        $params = ['fragment' => $primary_organism->id, 'external' => TRUE];
        $path = '';
      }
      $output = $right_arrow . ' ' . $primary_organism->name
        . ' (' . l($primary_organism->id, $path, $params) . ')';
    }
  }
  return $output;
}
