<?php

/**
 * @file
 * Contains static 'NcbiTaxonomy' class.
 */

/**
 * Manages requests to NCBI Taxonomy API.
 *
 * Probably other (or newer) API:
 * https://www.ncbi.nlm.nih.gov/datasets/docs/v2/api/rest-api/
 *
 * @package tpps
 * @author Vlad Savitsky <vlad.savitsky@gmail.com>
 */
class NcbiTaxonomy {

  // Key used to label source of the data stored in database.
  // See class 'OrganismTaxonomy'.
  const KEY = 'ncbi';

  // The API URL to search items.
  const SEARCH_URL = 'https://eutils.ncbi.nlm.nih.gov/entrez/eutils/esearch.fcgi';

  // The API URL to fetch items.
  const FETCH_URL = 'https://eutils.ncbi.nlm.nih.gov/entrez/eutils/efetch.fcgi';

  /**
   * Name of the list of the accepted synonym names in 'chado.organism' table.
   *
   * Note: real synonyms must be stored in 'chado.organismprop' table.
   *
   * Class 'StateList' is using to manage this list.
   * This list is used for reports:
   * - /admin/reports/tpps/organism/synonym/ncbi/accepted.
   * - /admin/reports/tpps/organism/synonym/gbif/accepted.
   */
  const ACCEPTED_SYNONYM_LIST = 'organism_synonym_' . self::KEY . '_accepted_list';

  /**
   * Generates URL to the species page.
   *
   * @param int $taxonomy_id
   *   Taxonomy Id.
   *
   * @return string
   *   Returns URL.
   */
  public static function getUrl($taxonomy_id) {
    return url(
      'https://www.ncbi.nlm.nih.gov/Taxonomy/Browser/wwwtax.cgi',
      ['query' => ['id' => $taxonomy_id]]
    );
  }

  /**
   * Builds direct URL to the API.
   *
   * Used in 'Organism's Taxonomy' report.
   *
   * @param string $organism_name
   *   Full organism name.
   *
   * @return string
   *   Returns URL.
   */
  public static function getApiUrl($organism_name) {
    $url = 'https://eutils.ncbi.nlm.nih.gov/entrez/eutils/esearch.fcgi';
    $formatted_organism_name = implode('+', explode(' ', $organism_name));
    $query = [
      'db' => 'taxonomy',
      'term' => "{$formatted_organism_name}[Scientific+Name]",
      'api_key' => variable_get('tripal_eutils_ncbi_api_key'),
    ];
    return url($url, ['query' => $query]);
  }

  /**
   * Gets NCBI Taxonomy Term data.
   *
   * @param int $taxonomy_id
   *   NCBI Taxonomy Id.
   *
   * @return string
   *   Returns NCBI response in XML-format.
   *
   * @throws Exception
   *   When API-request failed.
   */
  public static function requestTerm($taxonomy_id) {
    if (empty($taxonomy_id)) {
      return FALSE;
    }

    // Use Endpoint with full data.
    $query = [
      'db' => 'taxonomy',
      'id' => $taxonomy_id,
      'api_key' => variable_get('tripal_eutils_ncbi_api_key'),
      'retmode' => 'xml',
    ];

    try {
      $xml = (new RestApi([
        'url' => static::FETCH_URL,
        'query' => $query,
        'tag' => 'NCBI name by taxonomy id: ' . $taxonomy_id,
        'cache' => variable_get('tpps_organism_ncbi_use_cache', TRUE),
      ]))->get()->response();

      return trim(str_replace("\r\n", "\n", $xml));
    }
    catch (Exception $e) {
      $message = $e->getMessage();
      $stack = debug_backtrace(!DEBUG_BACKTRACE_PROVIDE_OBJECT | DEBUG_BACKTRACE_IGNORE_ARGS, 3);
      watchdog('tpps', '@message <pre>@backtrace</pre>',
        ['@message' => $message, '@backtrace' => print_r($stack, 1)],
        WATCHDOG_ERROR
      );
      drupal_set_message($e->getCode() . ' ' . $message);
    }
  }

  /**
   * Gets organism primary name by taxonomy id from NCBI database.
   *
   * @param int $taxonomy_id
   *   NCBI Taxonomy Id.
   *
   * @return mixed
   *   Returns (string) organism primary name.
   *   Returns FALSE when $taxonomy_id is empty.
   *   Returns NULL if no data found by $taxonomy_id (taxon doesn't exist).
   *
   * @throws Exception
   *   When API-request failed.
   */
  public static function getPrimaryName($taxonomy_id) {
    $xml = static::requestTerm($taxonomy_id);
    if (preg_match('/<Taxon>/', $xml)) {
      // Exists. Not empty response.
      preg_match('/<ScientificName>(.+)<\/ScientificName>/', $xml, $matches);
      $name = $matches[1] ?? FALSE;
      return trim($name);
    }
    return NULL;
  }

  /**
   * Gets Taxonomy Id.
   *
   * @param mixed $organism_key
   *   Organism Name or Organism Id.
   *   AJAX-requests from browser uses name but Batch Update uses id.
   *
   * @return array
   *   Returns associative arrayn with keys:
   *   - 'taxonomy_id': (int) Taxonomy id.
   *   - 'primary_name': (string|null) Primary (accepted) organism name.
   *   - 'primary_id': (int|null) Primary organism id.
   *
   * @throws Exception
   *   When request to NCBI API fails.
   */
  public static function getId($organism_key) {
    // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
    // The same code.
    $organism_key = check_plain($organism_key);
    $organism = NULL;

    try {
      // Get taxonomy id from local DB.
      $organism = new Organism($organism_key);
      $taxonomy = OrganismTaxonomy::load($organism->id, static::KEY);
      $taxonomy_id = $taxonomy[static::KEY] ?? NULL;
      if (!empty($taxonomy_id)) {
        if ($debug_mode ?? FALSE) {
          throw new Exception('Debug.');
        }
        $output = [
          'organism_name' => $organism->name,
          'is_synonym' => FALSE,
          'primary_name' => $organism->name,
          'primary_id' => $organism->id,
          'taxonomy_id' => (int) $taxonomy_id,
        ];
        return $output;
      }
      else {
        // If Taxonomy Id wasn't found we load organism from DB
        // to get organism's id by name and use it later.
        $organism->load();
        $organism_key = $organism->name;
        throw new Exception('Taxonomy Id not found in local DB.');
      }
    }
    catch (Exception $e) {
      // Get taxonomy id from remote DB.
      // Taxonomy id of the primary name will be returned for synonym name
      // because synonym name doesn't have taxonomy id.
      if (is_numeric($organism_key)) {
        // Organism id.
        // Organism wasn't found in local DB.
        // Taxonomy id can't be found because there is no organism name.
        watchdog('tpps', $e->getMessage(), [], WATCHDOG_WARNING);
        return NULL;
      }
      else {
        // Organism name.
        $output = NULL;
        // Organism wasn't found in local DB but it's not a problem.
        $organism_name = $organism_key;
        // Let's search it in external taxonomy database.

        // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
        // Custom code starts.
        $xml = static::getInfo($organism_name);
        if (preg_match('/<OutputMessage>No items found\.<\/OutputMessage>/', (string) $xml)) {
          // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
          // Custom code ends.

          // Taxonomy Id not found.
          OrganismTaxonomy::save($organism->id, static::KEY, NULL);
          return $output;
        }
        else {
          // Item was found.
          // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
          // >>> Custom code starts.

          preg_match('/<Id>(\d+)<\/Id>/', (string) $xml, $matches);
          $id = $matches[1] ?? '';
          $taxonomy_id = (empty($id) ? NULL : (int) $id);
          // Get organism primary name.
          // WARNING: Primary name could be different from given organism name.
          $primary_name = static::getPrimaryName($taxonomy_id);
          // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
          // <<< Custom code ends.
          if (empty($primary_name)) {
            return NULL;
          }
          else {
            $primary_id = NULL;
            if ($organism_name == $primary_name) {
              $primary_id = $organism->id;
              StateList::remove(
                static::ACCEPTED_SYNONYM_LIST,
                $primary_id
              );
            }
            else {
              // Primary name and organism name (synonym) are different.
              $primary_organism = new Organism();
              $primary_organism->setName($primary_name);
              if (
                $organism->getShortName() == $primary_organism->getShortName()
              ) {
                // Short names are equal but full names (including authority,
                // year) are different.
                $primary_id = $organism->id;
                StateList::remove(
                  static::ACCEPTED_SYNONYM_LIST,
                  $primary_id
                );
              }
              else {
                // Primary name is totally different.
                $primary_organism->findId();
                if (empty($primary_organism->id)) {
                  if (
                    !empty($primary_organism->species)
                    && !empty($primary_organism->genus)
                  ) {
                    // No need to store if only $id property was set because
                    // it was already found in DB by findId() method.
                    $primary_organism->save();
                  }
                }
                $primary_id = $primary_organism->id ?? NULL;
                if (!empty($primary_id)) {
                  StateList::add(
                    static::ACCEPTED_SYNONYM_LIST,
                    // Value => Key,
                    // Synonym Id -> Primary Id.
                    (int) $primary_id,
                    (int) $organism->id
                  );
                }
              }
            }
            // Save relation between taxonomy_id and organism name.
            OrganismTaxonomy::save(
              $primary_id,
              static::KEY,
              $taxonomy_id
            );
          }
          $output = [
            'organism_name' => $organism->name,
            'is_synonym' => ($organism->name != $primary_name),
            'taxonomy_id' => $taxonomy_id,
            'primary_name' => $primary_name,
            'primary_id' => $primary_id,
          ];
          return $output;
        }
      }
    }
    return NULL;
  }

  /**
   * Gets list of synonyms.
   *
   * @param int $taxonomy_id
   *   GBIF Taxonomy Id.
   *
   * @return mixed
   *   Returns list of synonyms or NULL.
   *
   * @throws Exception
   *   When API-request failed.
   */
  public static function getSynonymList($taxonomy_id) {
    if (empty($taxonomy_id)) {
      return FALSE;
    }
    // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
    // Get synonym_list.
    $synonym_list = [];

    $xml = static::requestTerm($taxonomy_id);
    preg_match_all('/<(?:Synonym|DispName)>(.*?)<\/(?:Synonym|DispName)>/s', $xml, $matches);
    $synonym_list = $matches[1];
    return $synonym_list;
  }

  /**
   * Gets organism info.
   *
   * @param string $organism_name
   *   Organism name (canonical or synonym).
   *
   * @return array
   *   Returns API response.
   */
  public static function getInfo($organism_name) {
    try {
      $query = [
        'db' => 'taxonomy',
        'term' => check_plain($organism_name),
        'api_key' => variable_get('tripal_eutils_ncbi_api_key'),
      ];
      $xml = (new RestApi([
        'url' => static::SEARCH_URL,
        'query' => $query,
        'tag' => 'NCBI Taxonomy: ' . $organism_name,
        'cache' => variable_get('tpps_organism_ncbi_use_cache', TRUE),
        'delay' => variable_get('tpps_ncbi_api_delay', 300),
      ]))->get()->response();
      if (!is_array($xml)) {
        $xml = trim(str_replace("\r\n", "\n", $xml));
        return $xml;
      }
      else {
        // Example: [
        //   'error' => 'API rate limit exceeded',
        //   'api-key' => '',
        //   'count' => '11',
        //   'limit' => '10',
        // ].
        if (!empty($xml['error'])) {
          $message = 'NCBI error: @error_message';
          $params = ['@error_message' => $xml['error']];
        }
        else {
          $message = 'NCBI response: <pre>@message</pre>';
          $params = ['@message' => var_export($xml, 1)];
        }
        // watchdog('tpps', $message, $params, WATCHDOG_ERROR);
        throw new Exception((string) t($message, $params));
      }
    }
    catch (Exception $e) {
      $message = $e->getMessage();
      $stack = debug_backtrace(!DEBUG_BACKTRACE_PROVIDE_OBJECT | DEBUG_BACKTRACE_IGNORE_ARGS, 3);
      watchdog('tpps', '@message <pre>@backtrace</pre>',
        ['@message' => $message, '@backtrace' => print_r($stack, 1)],
        WATCHDOG_ERROR
      );
      drupal_set_message($e->getCode() . ' ' . $message, 'error');
    }
  }

  /**
   * Prints pretty XML.
   *
   * How to use:
   * dpm(NcbiTaxonomy::printXml($info));
   *
   * @param string $xml
   *   XML-string without formatting and linebreaks.
   *
   * @return string
   *   Human-readable XML.
   */
  public static function printXml($xml) {
    $dom = new DOMDocument();
    $dom->preserveWhiteSpace = FALSE;
    $dom->formatOutput = TRUE;
    $dom->loadXML($xml);
    return $dom->saveXML();
  }

  /**
   * Checks if given BioProject Id is valid.
   *
   * @param string $bio_project_id
   *   BioProject Id. E.g., 'PRJNA429695'.
   *
   * @return bool
   *   Returns TRUE if BioProject Id was found and FALSE otherwise.
   *
   * @throws Exception
   *   If curl request failed.
   */
  public static function isValidBioProjectId($bio_project_id) {
    $query = [
      'retmax' => 0,
      'usehistory' => 'y',
      'db' => 'bioproject',
      'term' => check_plain($bio_project_id),
      'api_key' => variable_get('tripal_eutils_ncbi_api_key'),
    ];
    $xml = (new RestApi([
      'url' => static::SEARCH_URL,
      'query' => $query,
      'tag' => 'NCBI BioProject Id Validation: ' . $bio_project_id,
      'cache' => variable_get('tpps_organism_ncbi_use_cache', TRUE),
    ]))->post()->response();

    if (!is_array($xml)) {
      $xml = trim(str_replace("\r\n", "\n", $xml));
    }
    else {
      if (!empty($xml['error'])) {
        watchdog('tpps', 'NCBI error: @error_message',
          ['@error_message' => $xml['error']], WATCHDOG_ERROR
        );
      }
      else {
        watchdog('tpps', 'NCBI response: <pre>@message</pre>',
          ['@message' => var_export($xml, 1)], WATCHDOG_ERROR
        );
      }
    }

    if ($debug_mode ?? FALSE) {
      dpm(static::printXml($xml));
    }
    // Process response.
    // The other pattern: '<OutputMessage>No items found.</OutputMessage>'.
    return (bool) preg_match('/<Count>1<\/Count>/', $xml);
  }

  /**
   * Loads Taxonomy Id from database.
   *
   * @param mixed $organism_key
   *   Organism Name or Organism Id.
   *   AJAX-requests from browser uses name but Batch Update uses id.
   *
   * @return int|null
   *   Returns Taxonomy Id or NULL if not found.
   *
   * @throws Exception
   *   When organism wasn't found.
   */
  public static function loadTaxonomyId($organism_key) {
    $organism_key = check_plain($organism_key);
    $organism = new Organism($organism_key);
    $taxonomy = OrganismTaxonomy::load($organism->id, static::KEY);
    $taxonomy_id = $taxonomy[static::KEY] ?? NULL;
    return $taxonomy_id;
  }

  /**
   * Gets list of the accepted synonym names stored in 'chado.organism' table.
   *
   * @return array|false
   *   Returns list of organism ids.
   *   Returns FALSE if class 'StateList' not found.
   */
  public static function getAcceptedSynonymList() {
    if (class_exists('StateList')) {
      return StateList::getList(static::ACCEPTED_SYNONYM_LIST);
    }
    return FALSE;
  }

  /**
   * Clears list of the accepted synonyms.
   *
   * To generate this run Batch Taxonomy Id update.
   *
   * @return bool
   *   Returns TRUE if list was really cleared and FALSE otherwise.
   */
  public static function clearAcceptedSynonymList() {
    if (class_exists('StateList')) {
      StateList::clearList(static::ACCEPTED_SYNONYM_LIST);
      return TRUE;
    }
    return FALSE;
  }

  /**
   * Implements class alter hook 'alterReportList'.
   *
   * @param array $list
   *   Report List menu item's metadata.
   */
  public static function alterReportList(array &$list) {
    $list['tpps']['organism']['ncbi'] = [
      'missing' => [
        'title' => variable_get('tpps_report_organism_ncbi_missing_title',
          'Organisms without  NCBI Taxonomy Ids'),
        'description' => t('List of organisms which are missing NCBI Taxonomy Ids.'),
        'admin_panel' => FALSE,
      ],
    ];
  }

}
