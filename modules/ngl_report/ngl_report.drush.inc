<?php

/**
 * @file
 * Drush helper function.
 */

/**
 * Implements hook_drush_cache_clear().
 *
 * Usage: drush cc ngl_report
 */
function ngl_report_drush_cache_clear(array &$types) {
  $types['ngl_report'] = '_ngl_report_cache_clear';
}

/**
* Utility function that clears all the entries in our cache bin.
*/
function _ngl_report_cache_clear() {
  cache_clear_all('*', NGL_REPORT_CACHE_BIN, TRUE);
}
