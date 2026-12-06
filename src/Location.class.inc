<?php

/**
 * @file
 * Contains 'Location' class.
 */

/**
 * Tree geo-location.
 *
 * @package tpps
 * @author Vlad Savitsky <vlad.savitsky@gmail.com>
 */
class Location {

  // Types of the coordinate projection.
  const UNKNOWN = 0;
  const WGS_84 = 1;
  const NAD_83 = 3;
  const ETRS_89 = 4;
  const CUSTOM_LOCATION = 2;

  public static function getTypeOptions() {
    return [
      Location::UNKNOWN => t('- Select -'),
      Location::WGS_84 => t('WGS 84'),
      Location::NAD_83 => t('NAD 83'),
      Location::ETRS_89 => t('ETRS 89'),
      Location::CUSTOM_LOCATION => t('Custom Location (brief description)'),
    ];
  }

}
