<?php

/**
 * @file
 * TPPS Submission View.
 */

/**
 * Menu callback. TPPS Study View Form.
 */
function tpps_submission_purge_form(array $form, array &$form_state, $accession = '') {
  TppsForm::validateAccession($accession);

  // Check if submission exists.
  $submission = new Submission($accession);
  if ($submission->doesNotExist()) {
    $message = t("Submission @accession doesn't exists.", ['@accession' => $accession]);
    drupal_set_message($message, 'warning');
    drupal_goto('tpps/submission');
  }
  $message = t(
    'Are you sure you want to purge Submission @accession?',
    ['@accession' => $accession]
  );
  $cancel_redirect = 'tpps/submission';
  $description = (string) t("Submission @accession will be totally removed, including:",
    ['@accession' => $accession]
  ) . (string) theme('item_list', [
    'items' => [
      'Record in "public.tpps_submission" table',
      'All the files (in force mode)',
      "Submission's tags (in force mode)",
      "Zenodo Deposit (not yet published)",
      "Cached Submission",
      "Data loaded into database",
    ],
  ])
  . (string) t('Useful links:')
  . (string) theme('item_list', [
    'items' => [
      t('To partly remove submission use "!remove_page_link".',
      [
        '!remove_page_link' => l(t('Submission Remove page'),
          'tpps/submission/' . $accession . '/remove'
        ),
      ]),
      t('To review submission submission use "!view_page_link".', [
        '!view_page_link' => l(t('Submistion View page'),
          'tpps/submission/' . $accession . '/view'
        ),
      ]),
    ]
  ]);

  $confirm_button_text = t('Purge');
  $cancel_button_text = t('Cancel');
  // @TODO Get accession from URL (if it's safe).
  $form['tpps_submission_accession'] = [
    '#type' => 'hidden',
    '#value' => $accession,
  ];

  $form = confirm_form(
    $form,
    $message,
    $cancel_redirect,
    $description,
    $confirm_button_text,
    $cancel_button_text
  );
  $form['#attributes']['class'][] = 'tpps-submission';
  tpps_add_css_js('theme', $form);
  $form['actions']['cancel']['#attributes']['class'][] = 'btn form-button';
  return $form;
}

/**
 * Form submitter for 'tpps_form_page_1_settings_form' form.
 */
function tpps_submission_purge_form_submit(array $form, array &$form_state) {
  $accession = $form_state['values']['tpps_submission_accession'] ?? NULL;
  TppsForm::validateAccession($accession);
  // Purge study.
  $purge_options = [
    'clear_db' => TRUE,
    'remove_files' => TRUE,
  ];
  tpps_submission_load($accession)->purge($purge_options);

  drupal_goto('tpps/submission');
}
