<?php

/**
 * @file
 * This file contains miscellaneous API functions and Drupal hooks.
 */

/**
 * Implements hook 'alter_report_list'.
 *
 * @param array $list
 *   Report List menu item's metadata.
 */
function hook_zenodo_deposition_deleted($list) {
  dpm(var_export($list, 1));
}


class Hook {

  /**
   * Implements class alter hook 'alterReportList'.
   *
   * @param array $list
   *   Report List menu item's metadata.
   */
  public static function alterReportList(array &$list) {
    $list['tpps']['submission'] = [
      'weight' => 90,
      'imported' => [
        'title' => variable_get('tpps_report_submission_imported_title', 'Imported Submissions'),
        'description' => t('List of accession of imported submissions.'),
        'admin_panel' => TRUE,
      ],
    ];
  }

}
