/**
 * @file
 * Form Submit Button lock management for Drupal 7 (jQuery 1.10+).
 *
 * Features:
 * - Reusable across multiple forms on the same page via `.tpps_form_submit_lock`.
 * - Supports locking all submit buttons or specific buttons by CSS selector.
 * - Independent named locks: a button unlocks only when all its locks are gone.
 * - Persists lock state across Drupal #ajax form and button rebuilds using
 *   `Drupal.tpps.formSubmitLockList`.
 *
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * Activation in PHP:
 *   tpps_add_css_js('form_submit_locks', $form);
 *   // Automatically adds class 'tpps_form_submit_lock' to the <form> element.
 *
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * Custom Events API (triggered on the <form> element):
 *
 *   submit:lock   (lockName, [buttonSelector])
 *     Adds a named lock. Omit buttonSelector to lock all submit buttons.
 *
 *   submit:unlock (lockName, [buttonSelector])
 *     Removes a named lock. Omit buttonSelector to target the global lock list.
 *
 *   submit:reset  ([buttonSelector])
 *     Clears all locks for the form, or only for the specified buttonSelector.
 *
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * Usage Examples:
 *
 *   // 1. Lock / unlock ALL submit buttons in the form:
 *   $form.trigger('submit:lock', ['email_invalid']);
 *   $form.trigger('submit:unlock', ['email_invalid']);
 *
 *   // 2. Lock / unlock a SPECIFIC submit button by selector:
 *   $form.trigger('submit:lock', ['terms_agreement', '#edit-submit']);
 *   $form.trigger('submit:unlock', ['terms_agreement', '#edit-submit']);
 *
 *   // 3. Trigger from inside any field handler without knowing the form ID:
 *   $(this).closest('form').trigger('submit:lock', ['ajax_pending']);
 *
 *   // 4. Reset all locks for the entire form:
 *   $form.trigger('submit:reset');
 *
 *   // 5. Reset locks only for a specific button selector:
 *   $form.trigger('submit:reset', ['input[name="op_publish"]']);
 *
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * Registry Structure:
 *   Drupal.tpps.formSubmitLockList = {
 *     'my-form-id': {
 *       '*': { 'ajax_pending': true },
 *       '#edit-submit': { 'terms_agreement': true }
 *     }
 *   };
 */
/* global Drupal, jQuery */
(function ($, Drupal) {
  Drupal.tpps = Drupal.tpps || {};
  Drupal.tpps.formSubmitLockList = Drupal.tpps.formSubmitLockList || {};

  /**
   * Returns a stable registry key for the given form.
   *
   * Uses the form's HTML `id` attribute so the lock list survives DOM
   * replacements caused by Drupal #ajax rebuilds.
   *
   * @param {jQuery} $form
   *   The jQuery-wrapped <form> element.
   *
   * @return {string}
   *   The form's `id` attribute, or `'tpps_default_form'` if missing.
   */
  function getFormKey($form) {
    return $form.attr('id') || 'tpps_default_form';
  }

  /**
   * Retrieves (or initializes) the lock registry object for a specific form.
   *
   * @param {string} formKey
   *   The unique key identifying the form (returned by getFormKey()).
   *
   * @return {Object.<string, Object.<string, boolean>>}
   *   Map of target selectors (`'*'` or CSS selector) to `{ lockName: true }`.
   */
  function getFormRegistry(formKey) {
    if (!Drupal.tpps.formSubmitLockList[formKey]) {
      Drupal.tpps.formSubmitLockList[formKey] = {};
    }
    return Drupal.tpps.formSubmitLockList[formKey];
  }

  /**
   * Evaluates the registry and updates all submit buttons inside the form.
   *
   * Always re-queries the DOM for `input[type="submit"]` and
   * `button[type="submit"]` so buttons newly inserted by Drupal #ajax are
   * updated properly. Combines global (`'*'`) locks with any selector-specific
   * locks matching each button.
   *
   * Side effects on each submit button:
   * - Sets `disabled` property via `.prop('disabled', isLocked)`.
   * - Toggles CSS class `'is-submit-locked'`.
   * - Sets `title` attribute listing active lock names (or clears it).
   *
   * Side effects on the form:
   * - Toggles CSS class `'has-locked-submit'` if any submit button is disabled.
   *
   * @param {jQuery} $form
   *   The jQuery-wrapped <form> element.
   */
  function applyLockList($form) {
    var formKey = getFormKey($form);
    var registry = getFormRegistry(formKey);
    var $allSubmits = $form.find('input[type="submit"], button[type="submit"]');
    var globalLockList = registry['*'] ? Object.keys(registry['*']) : [];

    $allSubmits.each(function () {
      var $btn = $(this);
      var lockMap = {};
      var i;

      // 1. Collect global locks ('*') that apply to every submit button.
      for (i = 0; i < globalLockList.length; i++) {
        lockMap[globalLockList[i]] = true;
      }

      // 2. Collect button-specific locks whose selector matches this button.
      $.each(registry, function (selector, lockList) {
        if (selector !== '*' && $btn.is(selector)) {
          $.each(lockList, function (lockName) {
            lockMap[lockName] = true;
          });
        }
      });

      var activeLockList = Object.keys(lockMap);
      var isLocked = activeLockList.length > 0;

      $btn.prop('disabled', isLocked);
      $btn.toggleClass('is-submit-locked', isLocked);
      $btn.attr('title', isLocked ? 'Blocked by: ' + activeLockList.join(', ') : '');
    });

    var anyLocked = $allSubmits.filter(':disabled').length > 0;
    $form.toggleClass('has-locked-submit', anyLocked);
  }

  /**
   * Prints a readable report of active submit locks to the browser console.
   *
   * Can inspect either a single form (by ID string or jQuery object) or all
   * registered forms on the page when called with no arguments.
   *
   * Usage in browser console:
   *   Drupal.tpps.debugFormSubmitLockList();
   *   Drupal.tpps.debugFormSubmitLockList('my-form-id');
   *   Drupal.tpps.debugFormSubmitLockList($('#my-form-id'));
   *   Drupal.tpps.debugFormSubmitLockList(
   *     $('form.tpps_form_submit_lock').first()
   *   );
   *
   * @param {string|jQuery} [targetForm]
   *   Optional form `id` attribute or jQuery-wrapped <form> element.
   */
  Drupal.tpps.debugFormSubmitLockList = function (targetForm) {
    if (!window.console) {
      return;
    }

    var formKeys = [];
    if (typeof targetForm === 'string') {
      formKeys = [targetForm];
    }
    else if (targetForm && targetForm.jquery) {
      formKeys = [getFormKey(targetForm)];
    }
    else {
      formKeys = Object.keys(Drupal.tpps.formSubmitLockList);
    }

    if (!formKeys.length) {
      console.info('[tpps_form_submit_lock] No forms currently have active locks.');
      return;
    }

    $.each(formKeys, function (_, formKey) {
      var registry = Drupal.tpps.formSubmitLockList[formKey] || {};
      var $form = $('#' + formKey);
      var rows = [];

      if ($form.length) {
        var globalLockList = registry['*'] ? Object.keys(registry['*']) : [];

        $form.find('input[type="submit"], button[type="submit"]').each(function () {
          var $btn = $(this);
          var lockMap = {};
          var i;

          for (i = 0; i < globalLockList.length; i++) {
            lockMap[globalLockList[i]] = true;
          }

          $.each(registry, function (selector, lockList) {
            if (selector !== '*' && $btn.is(selector)) {
              $.each(lockList, function (lockName) {
                lockMap[lockName] = true;
              });
            }
          });

          var activeLockList = Object.keys(lockMap);
          rows.push({
            button: $btn.attr('id') || $btn.attr('name') || $btn.val() || '(unnamed)',
            disabled: $btn.prop('disabled'),
            locks: activeLockList.length ? activeLockList.join(', ') : '(none)'
          });
        });
      }

      var header = '[tpps_form_submit_lock] Form: #' + formKey;
      if (console.groupCollapsed) {
        console.groupCollapsed(header);
      }
      else {
        console.log(header);
      }

      console.log('Raw registry:', registry);
      if (rows.length) {
        if (console.table) {
          console.table(rows);
        }
        else {
          console.log('Buttons:', rows);
        }
      }
      else {
        console.log('Form element not found in DOM (showing raw registry only).');
      }

      if (console.groupEnd) {
        console.groupEnd();
      }
    });
  };

  // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

  /**
   * Drupal behavior that binds lock events and re-applies locks after #ajax.
   *
   * Event bindings are guarded by `.once('form-submit-lock')` so they are
   * attached only once per DOM <form> instance. `applyLockList()` runs on
   * every `attach` call so rebuilt forms/buttons keep their lock state.
   */
  Drupal.behaviors.formSubmitLock = {
    attach: function (context, settings) {
      // Match forms inside `context`, or `context` itself if replaced directly.
      var $forms = $('form.tpps_form_submit_lock', context)
        .add($(context).filter('form.tpps_form_submit_lock'));

      // If #ajax replaced only a child wrapper inside the form, locate its form.
      if (!$forms.length) {
        $forms = $(context).closest('form.tpps_form_submit_lock');
      }

      if (!$forms.length) {
        return;
      }

      $forms.once('form-submit-lock').each(function () {
        var $form = $(this);

        /**
         * Event: submit:lock
         * Adds a named lock to all buttons ('*') or a specific buttonSelector.
         */
        $form.on('submit:lock', function (e, lockName, buttonSelector) {
          if (!lockName) {
            return;
          }
          var registry = getFormRegistry(getFormKey($form));
          var targetKey = buttonSelector || '*';

          if (!registry[targetKey]) {
            registry[targetKey] = {};
          }
          registry[targetKey][lockName] = true;
          applyLockList($form);
        });

        /**
         * Event: submit:unlock
         * Removes a named lock and prunes empty selector entries from registry.
         */
        $form.on('submit:unlock', function (e, lockName, buttonSelector) {
          if (!lockName) {
            return;
          }
          var registry = getFormRegistry(getFormKey($form));
          var targetKey = buttonSelector || '*';

          if (registry[targetKey] && registry[targetKey][lockName]) {
            delete registry[targetKey][lockName];
            if (!Object.keys(registry[targetKey]).length) {
              delete registry[targetKey];
            }
          }
          applyLockList($form);
        });

        /**
         * Event: submit:reset
         * Clears locks for a single buttonSelector, or wipes the entire form.
         */
        $form.on('submit:reset', function (e, buttonSelector) {
          var formKey = getFormKey($form);

          if (buttonSelector) {
            var registry = getFormRegistry(formKey);
            if (registry[buttonSelector]) {
              delete registry[buttonSelector];
            }
          }
          else {
            Drupal.tpps.formSubmitLockList[formKey] = {};
          }

          applyLockList($form);
        });
      });

      // Re-apply persisted locks on initial load and after every #ajax update.
      $forms.each(function () {
        applyLockList($(this));
      });
    }
  };
})(jQuery, Drupal);
