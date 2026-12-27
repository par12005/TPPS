<?php

/**
 * @file
 * Drush helper function.
 */

/**
 * Implements hook_drush_cache_clear().
 *
 * Usage: drush cc class_hook
 */
function class_hook_drush_cache_clear(array &$types) {
  $types['class_hook'] = '_class_hook_cache_clear';
}

/**
* Utility function that clears all the entries in our cache bin.
*/
function _class_hook_cache_clear() {
  cache_clear_all('*', CLASS_HOOK_CACHE_BIN, TRUE);
}
