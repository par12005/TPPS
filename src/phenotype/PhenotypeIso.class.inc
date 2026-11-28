<?php

/**
 * @file
 * Contains 'PhenotypeIso' class.
 */

/**
 * Manages 'Phenotype Isotope/Mass Spectrometry' file field.
 *
 * File field appears when a user selects 'My phenotypes include results from
 * a mass spectrometry or isotope analysis' checkbox.
 *
 * @package tpps
 * @author Vlad Savitsky <vlad.savitsky@gmail.com>
 */
class PhenotypeIso extends FileField {

  // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
  // Required constants.
  //
  const TITLE = 'Phenotype Isotope/Mass Spectrometry';
  // HTML name of the field.
  const DOM_NAME = 'iso';
  // Name of the fieldset on PAGE 4.
  const DATA_TYPE = 'phenotype';
  // Integer Form Page number.
  const FORM_STEP = TPPS_PAGE_4;

  // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
  // Optional constants. Class specific.
  //
  // Name of the checkbox which specifies that phenotype "isotope" data file
  // must be used. When This checkbox is checked the normal phenotype data
  // file is required.
  // Note: there is also 'normal-check' checkbox.
  const CHECKBOX_NAME = 'iso-check';

  // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
  // Custom settings.
  //
  // Data Type's Id.
  const DATA_TYPE_PLANT_IDENTIFIER = 1;
  const DATA_TYPE_CLONE_NUMBER = 2;
  const DATA_TYPE_METABOLOMIC_DATA = 3;

  /**
   * Gets parents for checkbox which makes field required.
   *
   * @param int $organism_index
   *   Ordinal number on form.
   *
   * @return array
   *   Returns parents for the checkbox which makes this field required.
   */
  public static function getCheckboxParents($organism_index) {
    $organism_key = 'organism-' . $organism_index;
    return [
      $organism_key,
      static::DATA_TYPE,
      static::CHECKBOX_NAME
    ];
  }

  /**
   * Gets parents of the field.
   *
   * Usage:
   * To get parents for $form skip $organism_index.
   *   $parents = AssayDesign::getParents();
   * To get latest version or skip version detection - skip $form_state array.
   *   $parents = AssayDesign::getParents($organism_index);
   * To detect current version of the $form_state array:
   *   $parents = AssayDesign::getParents($organism_index, $form_state);
   *
   * @param int $organism_index
   *   Ordinal number on form.
   *   When empty list of parents will not include leading organism key element.
   *   E.g., 'organism-N'.
   * @param array $form_state
   *   Drupal Form State array.
   *   When empty latest version of the SubmissionForm will be used. When NOT
   *   empty then $form_state will be searched for SubmissionForm version.
   * @param string $dom_name
   *   When empty then static::DOM_NAME will be used.
   *   When non-empty it's a DOM-name of the subfield. For example:
   *   static::EXISTING_STUDY_FIELD_NAME.
   *
   * @return array
   *   Returns parents for the checkbox which makes this field required.
   */
  public static function getParents($organism_index = NULL, array $form_state = NULL, $dom_name = NULL) {
    // WARNING: Be sure to use 'default' key in switch block
    // or explicitly set latest version number here.
    $version = NULL;
    if (!is_null($organism_index) && !is_null($form_state)) {
      $version = SubmissionVersion::get($form_state);
    }
    $organism_key = NULL;

    switch ($version) {
      case 1:
      case 2:
      case 3:
      default:
        $parents = [
          static::DATA_TYPE,
          $dom_name ?? static::DOM_NAME,
        ];
        break;
    }

    if (!is_null($organism_index)) {
      $organism_key = 'organism-' . $organism_index;
      $parents = array_merge([$organism_key], $parents);
    }
    return $parents;
  }

  /**
   * Builds form fields for Phenotype Data file.
   *
   * @param int $organism_key
   *   The HTML id of the organism fieldset being populated.
   *   E.g., 'organism-1'.
   * @param array $form
   *   Drupal Form API Array.
   * @param array $form_state
   *   Drupal Form API State Array.
   */
  public static function build($organism_key, array &$form, array $form_state) {
    $allow_column_data_types = FALSE;
    $iso_check = tpps_get_ajax_value(
      $form_state,
      [
        $organism_key,
        static::DATA_TYPE,
        static::CHECKBOX_NAME
      ],
      NULL
    );
    if (empty($iso_check)) {
      return;
    }
    $form[$organism_key][static::DATA_TYPE]['iso'] = [
      '#type' => 'managed_file',
      '#title' => t('Phenotype Isotope/Mass Spectrometry file: *'),
      '#upload_location' => 'public://'
        . variable_get('tpps_phenotype_files_dir', 'tpps_phenotype'),
      '#upload_validators' => ['file_validate_extensions' => ['csv tsv']],
      '#description' => t('Please upload a file containing all of your '
        . 'isotope/mass spectrometry data. The format of this file is very '
        . 'important! The first column of your file should contain plant '
        . 'identifiers which match the plant identifiers you provided in '
        . 'your plant accession file, and all of the remaining columns '
        . 'should contain isotope or mass spectrometry data.'),
    ];
    if ($allow_column_data_types) {
      $form[$organism_key][static::DATA_TYPE]['iso']['columns'] = [
        '#description' => t('Please define which columns hold the required '
          . 'data: Plant Identifier, Clone Number, and Metabolomic Data.'
        ),
      ];
      $form[$organism_key][static::DATA_TYPE]['iso']['columns-options'] = [
        '#type' => 'hidden',
        '#value' => static::getColumnOptions(),
      ];
    }
  }

  /**
   * Validates Phenotype ISO file.
   *
   * This file used when checkbox "My phenotypes include results from a
   * mass spectrometry or isotope analysis" on Page 4 was checked.
   *
   * @param int $organism_index
   *   Ordinal number of organism on page.
   * @param array $form
   *   Drupal Form API Array.
   * @param array $form_state
   *   Drupal Form API State Array.
   */
  public static function validate($organism_index, array &$form, array &$form_state) {
    $debug_mode = FALSE;
    $allow_column_data_types = FALSE;

    if (!static::isSelected($organism_index, $form_state)) {
      return;
    }

    $parents = static::getParents($organism_index, $form_state);
    // @TODO Create a separate method to hide implementation.
    $form_field_error_name = implode('][', $parents);
    $file_element = TppsArray::get($form, $parents);

    if (empty($fid = static::getFileId($organism_index, $form_state))) {
      $message = t("Phenotype Isotope/Mass Spectrometry File: field is required.");
      form_set_error($form_field_error_name, $message);
      return;
    }

    // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
    // Validate columns.
    if ($allow_column_data_types) {
      $required_groups = [
        'Plant Identifier' => ['id' => [static::DATA_TYPE_PLANT_IDENTIFIER]],
        'Metabolomic Data' => ['metabolomic-data' => [static::DATA_TYPE_METABOLOMIC_DATA]],
      ];
      // @TODO Check if Accession file has column 'Clone Number'.
      $has = FALSE;
      if ($has) {
        $required_groups['Clone Number'] = [
          'clone_number' => [static::DATA_TYPE_CLONE_NUMBER]
        ];
      }
      // @todo Use FileField::validateColumns().
      $groups = tpps_file_validate_columns($form_state, $required_groups, $file_element);
      if (form_get_errors()) {
        return;
      }
    }

    // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
    // Validate number of 'Metabolomic data' columns.
    $headers = static::getFileHeader($organism_index, $form_state);

    // Will be 'A' for 1st column.
    $id_col_name = key($headers);
    while (($k = array_search(NULL, $headers))) {
      unset($headers[$k]);
    }
    // 'Tree Id' is required column and we should decrease number of columns
    // to get number of Metabolomic data columns.
    $num_columns = tpps_file_width($fid) - 1;
    $num_unique_columns = count(array_unique($headers)) - 1;

    if ($num_unique_columns != $num_columns) {
      form_set_error($form_field_error_name, t("Mass spectrometry/Isotope "
        . "file: some columns in the file you provided are missing or have "
        . "duplicate header values. Please either enter valid header values "
        . "for those columns or remove those columns, then reupload your file.")
      );
      return;
    }

    // Get correct accession file and it's metadata for current organism.
    $page3_values = $form_state['saved_values'][TPPS_PAGE_3] ?? NULL;
    $species_index = empty($page3_values['tree-accession']['check'])
      ? 'species-1' : 'species-' . $organism_index;
    $species = $page3_values['tree-accession'][$species_index];
    $tree_accession_file = $species['file'];
    $id_col_accession_name = $species['file-groups']['Tree Id']['1'];
    $acc_no_header = $species['file-no-header'];

    // Compare files.
    $missing_trees = tpps_compare_files(
      $fid,
      $tree_accession_file,
      $id_col_name,
      $id_col_accession_name,
      // @TODO Use actual 'no-header' value of the iso phenotype file.
      FALSE,
      $acc_no_header
    );
    // Note: original code checked if $missing_tree is empty to show error
    // message which is wrong and was fixed but could block submission.
    if (!empty($missing_trees)) {
      $message = "Mass spectrometry/Isotope file: We detected Plant "
        . "Identifiers that were not in your Plant Accession file. Please "
        . "either remove these plants from your file, or add them to your "
        . "Plant Accession file. The Plant Identifiers we found were: !list.";
      $params = [
        '!list' => theme('item_list', ['items' => $missing_trees, 'type' => 'OL']),
      ];
      form_set_error($form_field_error_name, t($message, $params));
    }
    if ($debug_mode ?? FALSE) {
      form_set_error('debug', 'DEBUG');
      return;
    }
    if (!form_get_errors()) {
      // Preserve file if it is valid.
      tpps_preserve_valid_file($form_state, $fid, $organism_index, "Phenotype_Data");
    }
  }

  /**
   * Gets list of column data types.
   *
   * @return array
   *   Returns list of options to be used in dropdown menu.
   */
  public static function getColumnOptions() {
    return [
      // 1st item will be selected by default so if there is a lot columns it's
      // easier to change order than manually set it.
      // @TODO Implement pre-selection or suggestions for the columns.
      self::DATA_TYPE_METABOLOMIC_DATA => 'Metabolomic Data',
      self::DATA_TYPE_PLANT_IDENTIFIER => 'Plant Identifier',
      self::DATA_TYPE_CLONE_NUMBER => 'Clone Number',
      '0' => 'N/A',
    ];
  }

  /**
   * Processes a file.
   *
   * Note: called from /forms/submit/submit_all.php script.
   *
   * @param int $organism_index
   *   Ordinal organism number on page.
   * @param array $shared_state
   *   Submission's Shared State.
   * @param array $options
   *   Necessary data.
   */
  public static function process($organism_index, array $shared_state, array &$options = []) {
    if (!static::isSelected($organism_index, $shared_state)) {
      return;
    }
    $fid = static::getFileId($organism_index, $shared_state);
    tpps_add_project_file($shared_state, $fid);

    $options['iso'] = TRUE;
    $options['file_headers'] = static::getFileHeader($organism_index, $shared_state);
    $options['meta'] = [
      'desc' => "Mass Spectrometry",
      // Unit name replaced with Unit Id (cvterm_id for 'chemical substance').
      // Outdated: 'unit' => "intensity (arbitrary nits)".
      'unit' => 139527,
      'unit_id' => 139527,
      'attr_id' => tpps_load_cvterm('intensity')->cvterm_id,
      // Manual term for MASS Spec.
      'struct_id' => tpps_load_cvterm('whole plant')->cvterm_id,
    ];

    tpps_log('ISO_FID: ' . $fid, [], TRIPAL_DEBUG);
    tpps_log('Processing phenotype_data file data...', [], TRIPAL_INFO);
    tpps_file_iterator($fid, 'tpps_process_phenotype_data', $options);
    tpps_log('Inserting phenotype_data into database using insert_multi...', [], TRIPAL_INFO);
    // [VS]
    $id_list = tpps_chado_insert_multi($options['records'], ['fks' => 'phenotype']);
    tpps_log('Done.', [], TRIPAL_INFO);
  }

  /**
   * Checks if "Iso" checkbox was selected.
   *
   * Checkbox title:
   * "My phenotypes include results from a mass spectrometry or isotope analysis".
   *
   * @param int $organism_index
   *   Ordinal number of organism at page.
   * @param array $form_state
   *   Drupal Form State array.
   *
   * @return mixed
   *   Returns TRUE if checkbox was selected and FALSE otherwise.
   *   Returns NULL if field wasn't found.
   */
  public static function isSelected($organism_index, array $form_state) {
    $parents = static::getCheckboxParents($organism_index);
    $key_exists = NULL;
    if (!empty($form_state['values'])) {
      $value = TppsArray::get(
        $form_state['values'],
        $parents,
        $key_exists
      );
      if ($key_exists) {
        return $value;
      }
    }
    if (!empty($form_state['saved_values'][TPPS_PAGE_4])) {
      $value = TppsArray::get(
        $form_state['saved_values'][TPPS_PAGE_4],
        $parents,
        $key_exists
      );
      if ($key_exists) {
        return $value;
      }
    }
    return NULL;
  }

}
