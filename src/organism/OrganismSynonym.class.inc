<?php

/**
 * @file
 * Contains 'OrganismSynonym' class.
 *
 * Rank.
 * We assume that rank is the sequence of whole numbers starting from 0.
 * Rank represents ordinal number of the synonym of the same organism_id.
 *
 * Value.
 * If string then treated as synonym name.
 * If integer then treated as primary organism id.
 */

/**
 * Manages TPPS OrganismSynonym.
 *
 * @package tpps
 * @author Vlad Savitsky <vlad.savitsky@gmail.com>
 */
class OrganismSynonym {

  /**
   * Name of the table where data is stored.
   */
  const TABLE = 'chado.organismprop';

  /**
   * CvTerm Id for 'Synonym'.
   *
   * See: chado.cvterm.name.
   * 'Synonym. An alternative for a word. [http://edamontology.org]'.
   * Emily: cvterm_id 50375 is preferable as it uses the EDAM ontology
   * rather than local.
   */
  const CVTERM_ID = 50375;

  /**
   * Gets organism id by key (which could be name or id).
   *
   * @param mixed $organism_key
   *   Organism Key (name or id).
   *
   * @return int
   *   Returns Organism Id.
   *
   * @throws Exception
   *   If Organism Id couldn't be found by name.
   *   If given $organism_key is nor number neither string.
   */
  public static function getOrganismId($organism_key) {
    if (is_int($organism_key)) {
      return (int) $organism_key;
    }
    elseif (is_string($organism_key)) {
      $id = tpps_organism($organism_key)->id;
      if (empty($id)) {
        $message = t("Organism Id can't be found for name: '@key'",
          ['@key' => $organism_key]);
        throw new Exception((string) $message);
      }
      return (int) $id;
    }
    else {
      $message = "Unsupported type of the organism key: @key_dump";
      $stack = debug_backtrace(!DEBUG_BACKTRACE_PROVIDE_OBJECT | DEBUG_BACKTRACE_IGNORE_ARGS, 10);
      $params = [
        '@key_dump' => var_export($organism_key, 1),
        '!stack' => print_r($stack, 1),
      ];
      watchdog('tpps', $message . '<pre>!stack</pre>', $params);
      throw new Exception((string) t($message, $params));
    }
  }

  /**
   * Searches Organism Id by synonym's name.
   *
   * @param int $synonym_name
   *   Organism's synonym name.
   *
   * @return mixed
   *   Returns organism Id or NULL.
   */
  public static function getId($synonym_name) {
    return db_select(static::TABLE, 'cop')
      ->fields('cop', ['organism_id'])
      ->condition('cop.type_id', static::CVTERM_ID)
      ->condition('cop.value', $synonym_name)
      ->range(0, 1)
      ->execute()
      ->fetchField();
  }

  /**
   * Gets data for 'Organism Synonym' report.
   *
   * Cache: ~20 msec / ~2 msec.
   *
   * @param int $organism_key
   *   Organism Key (id or name).
   *
   * @return array
   *   If $organsim_key is empty then returns all the synonyms.
   *   Each item of the array has format:
   *   - key (int) primary organism id,
   *   - value (array) List of the synonym names, where key is property id and
   *     value is synonym name.
   *   If $organism_key is not empty then array has only data for this organism
   *   without primary organism id. For example:
   *   [
   *     124 => 'Larix decidua x Larix kaempferi',
   *     324 => 'Larix eurolepis',
   *     432 => 'Larix x eurolepis',
   *     455 => 'Larix x leptoeuropaea',
   *   ].
   *
   * @throws Exception
   *   If Organism Id couldn't be found by name.
   *   If given $organism_key is nor number neither string.
   */
  public static function get($organism_key = NULL, $reset = FALSE) {
    $default_value = [];

    $cid = __METHOD__;
    $cache_bin = TPPS_CACHE_BIN ?? 'cache';
    $cache = cache_get($cid, $cache_bin);
    $key = $cid;
    if ($reset || empty($cache) || empty($cache->data[$key])) {
      $content = $default_value;
      // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
      $query = db_select('chado.organism', 'co');
      // Join table in this order to show all organisms even if they
      // doesn't have synonyms.
      $query->innerJoin(OrganismSynonym::TABLE, 'cop', 'cop.organism_id = co.organism_id');
      $query->condition('cop.type_id', OrganismSynonym::CVTERM_ID);
      $query->addField('co', 'organism_id', 'primary_id');
      $query->addField('cop', 'value', 'synonym_name');
      $query->addField('cop', 'organismprop_id', 'prop_id');
      $query->isNotNull('cop.value');

      $query->orderBy('co.organism_id');
      $result = $query->execute()->fetchAll(PDO::FETCH_ASSOC);

      // Change structure of the output array.
      foreach ($result as $item) {
        $oid = (int) $item['primary_id'];
        if (!isset($content[$oid])) {
          $content[$oid] = [];
        }
        $content[$oid][(int) $item['prop_id']] = $item['synonym_name'];
      }
      // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
      $cache->data[$key] = $content;
      cache_set($cid, $cache->data, $cache_bin);
    }
    $content = $cache->data[$key] ?? $default_value;
    if (empty($organism_key)) {
      return $content;
    }
    else {
      $organism_id = OrganismSynonym::getOrganismId($organism_key);
      return $content[$organism_id] ?? NULL;
    }
  }

  /**
   * Loads list of the synonyms for organism.
   *
   * @param mixed $organism_key
   *   Organism Key (id or name).
   *
   * @return array
   *   Returns list of the synonyms sorted by 'rank' column or empty array.
   *   Format: [
   *     < oranismprop_id > => < synonym name >,
   *     18454 => 'Pinus halepensis subsp. brutia',
   *   ]
   *   Note: if give $organism_key belong to the primary (or accepted) organism
   *   name then values will be string with synonym organism names.
   *   But if $organism_key is a synonym name (which was added to
   *   'chado.organism' db table) then vlaue will be an organism id of the
   *   primary (accepted, canonical) organism.
   *
   * @throws Exception
   *   If Organism Id couldn't be found by name.
   *   If given $organism_key is nor number neither string.
   */
  public static function load($organism_key) {
    $organism_id = static::getOrganismId($organism_key);
    $list = db_select(static::TABLE, 'cop')
      ->fields('cop', ['organismprop_id', 'value'])
      ->condition('cop.type_id', static::CVTERM_ID)
      ->condition('cop.organism_id', $organism_id)
      ->orderBy('cop.rank', 'ASC')
      ->execute()
      ->fetchAllKeyed();
    return $list ?? [];
  }

  /**
   * Checks if there is a record for synonym name.
   *
   * @param mixed $organism_key
   *   Organism Key (id or name).
   * @param mixed $synonym_name
   *   If string then treated as organism's synonym name.
   *   If integer then treated as primary organism id.
   *
   * @return bool
   *   Returns TRUE if synonym name found and FALSE otherwise.
   */
  public static function isExists($organism_key, $synonym_name) {
    return (
      // WARNING: Do NOT change the order of checks!
      !empty($synonym_list = static::load($organism_key))
      && TppsArray::searchInsensitive($synonym_name, $synonym_list)
    );
  }

  /**
   * Creates new record for organism synonym.
   *
   * @param mixed $organism_key
   *   Organism Key (id or name).
   * @param string $synonym_name
   *   The organism's synonym name.
   *   Note: 'chado.organismprop' table should be used only to store synonym
   *   names but not primary names which must be stored into 'chado.organism'.
   * @param bool $debug_mode
   *   Debug mode.
   *
   * @return int
   *   Returns id of the created or existing record.
   */
  public static function insert($organism_key, $synonym_name, $debug_mode = FALSE) {
    $synonym_list = static::load($organism_key);
    if (
      // WARNING: Do NOT change the order of checks!
      !empty($synonym_list)
      && $id = TppsArray::searchInsensitive($synonym_name, $synonym_list)
    ) {
      return $id;
    }
    $id = db_insert(static::TABLE)
      ->fields([
        'organism_id' => static::getOrganismId($organism_key),
        'type_id' => static::CVTERM_ID,
        'value' => $synonym_name,
        'rank' => count($synonym_list),
      ])
      ->execute();

    if ($debug_mode ?? FALSE) {
      watchdog('tpps', "Inserted synonym-relation to '@synonym_name' (#@id) "
        . "for organism '@organism_key'.",
        [
          '@id' => $id,
          '@organism_key' => $organism_key,
          '@synonym_name' => $synonym_name,
        ],
        WATCHDOG_INFO
      );
    }
    return $id;
  }

  /**
   * Removes organism's synonym.
   *
   * Ranks of the latest synonym will be updated to have sequence of
   * non-negative integers starting from 0.
   *
   * @param mixed $organism_key
   *   Organism Key (id or name).
   * @param mixed $synonym_name
   *   Optional. Default if NULL.
   *   If empty then all organism's synonyms will be removed.
   *   If string then treated as organism's synonym name.
   *   If integer then treated as primary organism id.
   *
   * @return bool
   *   Returns TRUE if any synonym was removed and FALSE otherwise.
   */
  public static function delete($organism_key, $synonym_name = NULL) {
    if (empty($organism_key)) {
      watchdog('tpps',
        // WARNING: Empty $organism_key lead to removement of the all synonyms.
        'Empty organism_key is not allowed in OrganismSynonym::delete()'
        // @todo Add stack.
      );
      return FALSE;
    }
    // Build main query to remove synonym.
    $organism_id = static::getOrganismId($organism_key);
    $query = db_delete(static::TABLE)
      ->condition('organism_id', $organism_id)
      ->condition('type_id', static::CVTERM_ID);

    if (empty($synonym_name)) {
      // All synonyms for given organism will be removed.
      return !empty($query->execute());
    }
    else {
      // Single synonym must be removed.
      $synonym_list = static::load($organism_key);
      $synonym_number = count($synonym_list);
      if ($synonym_number < 1) {
        // No synonyms found.
        return FALSE;
      }
      else {
        // Will be FALSE if $synonym_name wasn't found in $synonym_list.
        $removing_synonym_rank = TppsArray::searchInsensitive(
          $synonym_name,
          array_values($synonym_list)
        );
        if ($removing_synonym_rank !== FALSE) {
          $result = $query->condition('value', $synonym_name)->execute();
          if (empty($result)) {
            // Nothing was removed.
            return FALSE;
          }
          // Update rank of existing synonyms.
          if ($synonym_number == 1) {
            // No need to update rank because single item will be removed.
          }
          else {
            // Need to update rank.
            // List is sorted by 'rank' column value and we assume that
            // rank is the sequence of whole numbers starting from 0.
            // So we could set 'rank' of the latest synonym to the value
            // of the rank of removing synonym.
            $max_rank = $synonym_number - 1;
            db_update(static::TABLE)
              ->fields(['rank' => $removing_synonym_rank])
              ->condition('rank', $max_rank)
              ->condition('organism_id', $organism_id)
              ->condition('type_id', static::CVTERM_ID)
              ->execute();
          }
        }
        else {
          // Synonym wasn't found in the list of existing synonyms.
          $message = "Organism synonym '@synonym_name' can't be removed "
            . "because doesn't exist."
            . "<br />Organism Id: @organism_id."
            . "<br />Organism Key: @organism_key.";
          $params = [
            '@organism_id' => $organism_id,
            '@organism_key' => $organism_key,
            '@synonym_name' => $synonym_name,
          ];
          watchdog('tpps', $message, $params, WATCHDOG_ERROR);
          return FALSE;
        }
      }
    }
    return TRUE;
  }

  /**
   * Implements class alter hook 'alterReportList'.
   *
   * @param array $list
   *   Report List menu item's metadata.
   */
  public static function alterReportList(array &$list) {
    $list['tpps']['organism']['synonym'] = [
      'list' => [
        'title' => variable_get('tpps_report_organism_synonym_list_title',
          "Organism Synonym List"
        ),
        'description' => t('List of the synonyms for each organism.'),
        'admin_panel' => FALSE,
      ],
      'ncbi' => [
        'accepted' => [
          'title' => variable_get('tpps_report_organism_synonym_ncbi_accepted_title',
            "List of the NCBI Accepted Organism Synonym Names"
          ),
          'description' => t('List of the organism names treated as '
            . 'synonyms by NCBI but stored as accepted '
            . '(primary, canonical) organism name in "chado.organism" table.'),
          'admin_panel' => FALSE,
        ],
      ],
      'gbif' => [
        'accepted' => [
          'title' => variable_get('tpps_report_organism_synonym_gbif_accepted_title',
            "List of the GBIF Accepted Organism Synonym Names"
          ),
          'description' => t('List of the organism names treated as '
            . 'synonyms by GBIF but stored as accepted '
            . '(primary, canonical) organism name in "chado.organism" table.'),
          'admin_panel' => FALSE,
        ],
      ],
    ];
  }

}
