/**
 * @file
 *
 * TPPS Page 1. Manage organism synonym fields.
 */

/* global Drupal, jQuery */
(function($, Drupal) {
  Drupal.tpps = Drupal.tpps || {};
  Drupal.tpps.SynonymForm = Drupal.tpps.SynonymForm || {};

  var SynonymForm = {
    /**
     * Updates synonym fields according to given 'data'.
     *
     * @param fieldSelector string
     *   Selector of the organism input field.
     * @param data array
     *   Data received by 'getOrganismTaxonomyId' AJAX-request.
     */
    update: function(fieldSelector, data) {
      if (data.is_synonym) {
        this.fill(fieldSelector, data);
      }
      else {
        this.reset(fieldSelector);
      }
    },

    /**
     * Resets synonym fields with data and hides them.
     *
     * @param fieldSelector string
     *   Selector of the organism input field.
     */
    reset: function(fieldSelector) {
      let $synonymForm = $(fieldSelector)
        .parents('div.fieldset-wrapper').eq(0)
        .find('.tpps-organism-synonym-container');
      $synonymForm
        // Set primary name into field's label.
        .find('span.tpps-organism-primary-name').text('').end()
        // Set synonym name into field's label.
        .find('span.tpps-organism-synonym-name').text('').end()
        // Save synonym name for later use.
        .find('input.tpps-organism-synonym-name').text('').end()
        // Hide synonym selection field.
        .addClass('tpps-hidden');
      // Release submit button.
// console.log(
//   $(fieldSelector).parents('form.tpps_form_submit_lock').first()
// );
      Drupal.tpps.FormSubmitLock.unlock(
        $(fieldSelector).parents('form.tpps_form_submit_lock').first(),
        fieldSelector,
        'input.next-button.btn-primary.form-submit'
      );
      // Reset 'Use primary name?' dropdown menu field.
      $synonymForm
        .find('select.tpps-organism-use-primary-name')
        .val('0');
    },

    /**
     * Fills synonym fields with data and shows them.
     *
     * @param fieldSelector string
     *   Selector of the organism input field.
     * @param data array
     *   Data received by 'getOrganismTaxonomyId' AJAX-request.
     */
    fill: function(fieldSelector, data) {
      let $synonymForm = $(fieldSelector)
        .parents('div.fieldset-wrapper').first()
        .find('.tpps-organism-synonym-container');
      $synonymForm
        // Set primary name into field's label.
        .find('span.tpps-organism-primary-name').text(data.primary_name).end()
        // Set synonym name into field's label.
        .find('span.tpps-organism-synonym-name').text(data.organism_name).end()
        // Save synonym name for later use.
        // .find('input.tpps-organism-synonym-name').text(data.organism_name).end()
        // Show hidden synonym selection field.
        .removeClass('tpps-hidden')
        // Blink 3 times to get attention (2 times after field was show).
        .animate({opacity: 0}, 200).animate({opacity: 1}, 200)
        .animate({opacity: 0}, 200).animate({opacity: 1}, 200);
      // Lock submit button.
      Drupal.tpps.FormSubmitLock.lock(
        $(fieldSelector).parents('form.tpps_form_submit_lock').first(),
        fieldSelector,
        'input.next-button.btn-primary.form-submit'
      );

      // Add unlocking when user selected 'Yes',
      let $isSynonymField = $synonymForm
        .find('select.tpps-organism-use-primary-name')
        .on('change', function() {
          if ($(this).val() != '0') {
            if ($(this).val() == 'yes') {
              // Note: No need to check if value of the organism name wasn't
              // changed because each change will trigger new validation process.

              // Store synonym name in hidden field.
               $synonymForm
                .find('input.tpps-organism-synonym-name')
                .text(data.organism_name);
              // Replace synonym with primary in main organism name.
              $(fieldSelector)
                .parents('fieldset.form-wrapper').first()
                .find('input.tpps-organism-name')
                .val(data.primary_name);
              // Hide 'Use primary name' dropdown field.
            }
            Drupal.tpps.FormSubmitLock.unlock(
              $(fieldSelector).parents('form.tpps_form_submit_lock').first(),
              fieldSelector,
              'input.next-button.btn-primary.form-submit'
            );
            $(this).val('0');
            $synonymForm.addClass('tpps-hidden');
          }
        });
    }
  }

  Drupal.tpps.SynonymForm = SynonymForm;

})(jQuery, Drupal);
