/**
 * @file
 * Form Submit Button lock management for Drupal 7 (jQuery 1.10+).
 *
 * Features:
 * - Reusable across multiple forms on the same page via `.tpps_form_submit_lock`.
 * - Supports locking all submit buttons or specific buttons by CSS selector.
 * - Independent named locks: a button unlocks only when all its locks are gone.
 * - Persists lock state across Drupal #ajax form and button rebuilds using
 *   `Drupal.tpps.FormSubmitLock.list`.
 * - Preserves original button `title` attributes and stores active lock names
 *   in `data-submit-locks`.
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
 * Tip for Drupal #ajax:
 *   Prefer targeting buttons by `name` (e.g. `input[name="op_publish"]`) or a
 *   custom class rather than `#edit-*` IDs, since #ajax rebuilds can append
 *   suffixes like `--2`.
 *
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * Direct JS API:
 *   Drupal.tpps.FormSubmitLock.lock($form, 'email_invalid');
 *   Drupal.tpps.FormSubmitLock.unlock($form, 'email_invalid');
 *   Drupal.tpps.FormSubmitLock.reset($form, 'input[name="op_publish"]');
 *   Drupal.tpps.FormSubmitLock.debug();
 *   Drupal.tpps.FormSubmitLock.debug('my-form-id');
 *   Drupal.tpps.FormSubmitLock.debug($('#my-form-id'));
 *
 * Usage example:
 *  Drupal.tpps.FormSubmitLock.unlock(
 *    $(fieldSelector).parents('form.tpps_form_submit_lock').first(),
 *    fieldSelector,
 *    'input.next-button.btn-primary.form-submit'
 *  );
 *
 */
/* global Drupal, jQuery */
(function ($, Drupal) {
  Drupal.tpps = Drupal.tpps || {};

  var FormSubmitLock = {
    /**
     * Registry structure:
     * {
     *   'my-form-id': {
     *     '*': { 'ajax_pending': true },
     *     'input[name="op_publish"]': { 'terms_agreement': true }
     *   }
     * }
     */
    list: {},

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
    getFormKey: function ($form) {
      var id = $form.attr('id');
      if (!id) {
        if (window.console && console.warn) {
          console.warn(
            '[tpps_form_submit_lock] Form has no "id" attribute; falling back to "tpps_default_form". ' +
            'Multiple ID-less forms on the same page will share locks.',
            $form[0]
          );
        }
        return 'tpps_default_form';
      }
      return id;
    },

    /**
     * Retrieves (or initializes) the lock registry object for a specific form.
     *
     * @param {string} formKey
     *   The unique key identifying the form (returned by getFormKey()).
     *
     * @return {Object.<string, Object.<string, boolean>>}
     *   Map of target selectors (`'*'` or CSS selector) to `{ lockName: true }`.
     */
    getRegistry: function (formKey) {
      if (!this.list[formKey]) {
        this.list[formKey] = {};
      }
      return this.list[formKey];
    },

    /**
     * Collects all active lock names matching a specific submit button.
     *
     * Combines global (`'*'`) locks with any selector-specific locks matching
     * the button element.
     *
     * @param {jQuery} $btn
     *   The jQuery-wrapped submit button element.
     * @param {Object.<string, Object.<string, boolean>>} registry
     *   The form's lock registry.
     *
     * @return {Array.<string>}
     *   Unique list of active lock names.
     */
    getButtonLocks: function ($btn, registry) {
      var lockMap = {};
      var globalLocks = registry['*'] ? Object.keys(registry['*']) : [];
      var i;

      for (i = 0; i < globalLocks.length; i++) {
        lockMap[globalLocks[i]] = true;
      }

      $.each(registry, function (selector, lockList) {
        if (selector !== '*' && $btn.is(selector)) {
          $.each(lockList, function (lockName) {
            lockMap[lockName] = true;
          });
        }
      });

      return Object.keys(lockMap);
    },

    /**
     * Adds a named lock for all buttons ('*') or a specific buttonSelector.
     *
     * @param {jQuery} $form
     *   The jQuery-wrapped <form> element.
     * @param {string} lockName
     *   Unique identifier of the lock reason.
     * @param {string} [buttonSelector]
     *   Optional CSS selector to target specific submit button(s).
     */
    lock: function ($form, lockName, buttonSelector) {
      if (!lockName) {
        return;
      }
      var registry = this.getRegistry(this.getFormKey($form));
      var targetKey = buttonSelector || '*';

      if (!registry[targetKey]) {
        registry[targetKey] = {};
      }
      registry[targetKey][lockName] = true;
      this.apply($form);
    },

    /**
     * Removes a named lock and prunes empty selector entries from registry.
     *
     * @param {jQuery} $form
     *   The jQuery-wrapped <form> element.
     * @param {string} lockName
     *   Unique identifier of the lock reason to remove.
     * @param {string} [buttonSelector]
     *   Optional CSS selector targeted when the lock was added.
     */
    unlock: function ($form, lockName, buttonSelector) {
      if (!lockName) {
        return;
      }
      var registry = this.getRegistry(this.getFormKey($form));
      var targetKey = buttonSelector || '*';

      if (registry[targetKey] && registry[targetKey][lockName]) {
        delete registry[targetKey][lockName];
        if (!Object.keys(registry[targetKey]).length) {
          delete registry[targetKey];
        }
      }
      this.apply($form);
    },

    /**
     * Clears locks for a single buttonSelector, or wipes the entire form.
     *
     * @param {jQuery} $form
     *   The jQuery-wrapped <form> element.
     * @param {string} [buttonSelector]
     *   Optional CSS selector whose locks should be cleared.
     */
    reset: function ($form, buttonSelector) {
      var formKey = this.getFormKey($form);

      if (buttonSelector) {
        var registry = this.getRegistry(formKey);
        if (registry[buttonSelector]) {
          delete registry[buttonSelector];
        }
      }
      else {
        this.list[formKey] = {};
      }

      this.apply($form);
    },

    /**
     * Evaluates the registry and updates all submit buttons inside the form.
     *
     * Side effects on each submit button:
     * - Sets `disabled` property via `.prop('disabled', isLocked)`.
     * - Toggles CSS class `'is-submit-locked'`.
     * - Sets/removes `data-submit-locks` attribute listing active lock names.
     * - Preserves original `title` attribute in `.data('orig-title')` and
     *   restores it once unlocked (never leaks internal lock names to users).
     *
     * Side effects on the form:
     * - Toggles CSS class `'has-locked-submit'` if any submit button is disabled.
     *
     * @param {jQuery} $form
     *   The jQuery-wrapped <form> element.
     */
    apply: function ($form) {
      var self = this;
      var registry = this.getRegistry(this.getFormKey($form));
      var $allSubmits = $form.find('input[type="submit"], button[type="submit"]');

      $allSubmits.each(function () {
        var $btn = $(this);
        var activeLocks = self.getButtonLocks($btn, registry);
        var isLocked = activeLocks.length > 0;

        // Save original title once so we can safely restore it on unlock.
        if (typeof $btn.data('orig-title') === 'undefined') {
          var currentTitle = $btn.attr('title');
          $btn.data('orig-title', typeof currentTitle === 'string' ? currentTitle : '');
        }

        $btn.prop('disabled', isLocked);
        $btn.toggleClass('is-submit-locked', isLocked);

        if (isLocked) {
          $btn.attr('data-submit-locks', activeLocks.join(', '));
        }
        else {
          $btn.removeAttr('data-submit-locks');
          var origTitle = $btn.data('orig-title');
          if (origTitle) {
            $btn.attr('title', origTitle);
          }
          else {
            $btn.removeAttr('title');
          }
        }
      });

      var anyLocked = $allSubmits.filter(':disabled').length > 0;
      $form.toggleClass('has-locked-submit', anyLocked);
    },

    /**
     * Prints a readable report of active submit locks to the browser console.
     *
     * @param {string|jQuery} [targetForm]
     *   Optional form `id` attribute or jQuery-wrapped <form> element.
     */
    debug: function (targetForm) {
      if (!window.console) {
        return;
      }

      var self = this;
      var formKeys = [];

      if (typeof targetForm === 'string') {
        formKeys = [targetForm];
      }
      else if (targetForm && targetForm.jquery) {
        formKeys = [this.getFormKey(targetForm)];
      }
      else {
        formKeys = Object.keys(this.list);
      }

      if (!formKeys.length) {
        console.info('[tpps_form_submit_lock] No forms currently have active locks.');
        return;
      }

      $.each(formKeys, function (_, formKey) {
        var registry = self.list[formKey] || {};
        var $form = $('#' + formKey);
        var rows = [];

        if ($form.length) {
          $form.find('input[type="submit"], button[type="submit"]').each(function () {
            var $btn = $(this);
            var activeLocks = self.getButtonLocks($btn, registry);

            rows.push({
              button: $btn.attr('id') || $btn.attr('name') || $btn.val() || '(unnamed)',
              disabled: $btn.prop('disabled'),
              locks: activeLocks.length ? activeLocks.join(', ') : '(none)'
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
    }
  };

  Drupal.tpps.FormSubmitLock = FormSubmitLock;

  // ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::

  /**
   * Drupal behavior that binds lock events and re-applies locks after #ajax.
   *
   * Event bindings are guarded by `.once('form-submit-lock')` so they are
   * attached only once per DOM <form> instance. `apply()` runs on every
   * `attach` call so rebuilt forms/buttons keep their lock state.
   */
  var formSubmitLockBehavior = {
    attach: function (context, settings) {
      var Lock = Drupal.tpps.FormSubmitLock;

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

        $form
          .on('submit:lock', function (e, lockName, buttonSelector) {
            e.stopPropagation();
            Lock.lock($form, lockName, buttonSelector);
          })
          .on('submit:unlock', function (e, lockName, buttonSelector) {
            e.stopPropagation();
            Lock.unlock($form, lockName, buttonSelector);
          })
          .on('submit:reset', function (e, buttonSelector) {
            e.stopPropagation();
            Lock.reset($form, buttonSelector);
          });
      });

      // Re-apply persisted locks on initial load and after every #ajax update.
      $forms.each(function () {
        Lock.apply($(this));
      });
    }
  };
  Drupal.behaviors.formSubmitLock = formSubmitLockBehavior;

})(jQuery, Drupal);
