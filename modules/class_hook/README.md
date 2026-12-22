# Drupal 7 Class Hook Dispatcher

A lightweight, object-oriented hook system for Drupal 7 that mirrors Drupal's native procedural hooks (`module_implements()`, `module_invoke_all()`, and `drupal_alter()`). It automatically discovers hook implementations across enabled modules by reusing the `files[]` registry in each module's `.info` file.


## Features

* **Zero Extra Registration:** Reuses Drupal 7's existing `.info` `files[]` array and class autoloader.
* **Module Weight Support:** Executes class hooks in the exact order of enabled module weights (via `system_list('module_enabled')`).
* **Two-Tier Caching:** Uses `drupal_static()` and `cache_bootstrap` to avoid autoloading overhead on regular page requests.
* **Familiar API:** Mirrors standard Drupal 7 hook invocation and alteration patterns.


## Naming & File Conventions

For a class to be automatically discovered by the dispatcher, it **must** follow these conventions:

1. **Registered in `.info`:** The file must be listed in the module's `.info` file under `files[]`.
2. **File Suffix:** The filename must end with `.class.inc`.
3. **One Class Per File:** Each `.class.inc` file must contain a single class whose name exactly matches the filename (excluding the `.class.inc` suffix). Subdirectories are supported (e.g., `includes/MyOrderHandler.class.inc` → `MyOrderHandler`).
4. **Public Static Methods:** Hook methods must be declared as `public static`.
5. **No namespaces:** Drupal7 doesn't support PHP class namespaces.


## Quick Start

### 1. Register your class in `.info`

Add your class file to your module's `.info` file:

```ini
name = My Feature
description = Handles custom order events.
core = 7.x

files[] = includes/MyOrderHandler.class.inc
```

### 2. Implement the class and hook methods

Create `includes/MyOrderHandler.class.inc` and define your hook methods as `public static`:

```php
<?php

class MyOrderHandler {

  /**
   * Implements class hook 'onOrderComplete'.
   */
  public static function onOrderComplete($order) {
    // Perform custom logic when an order is completed.
    return array(
      'my_feature' => 'processed',
    );
  }

  /**
   * Implements class alter hook 'alterOrderData'.
   */
  public static function alterOrderData(&$data, &$context) {
    $data['processed_by'][] = __CLASS__;
  }

}
```

### 3. Invoke the hooks

Dispatch hooks from anywhere in your Drupal codebase:

```php
// Invoke all implementations and collect merged results.
$results = class_hook_invoke_all('onOrderComplete', $order);

// Pass data by reference to allow classes to alter it.
$order_data = array('total' => 100);
$context = array('user' => $GLOBALS['user']);
class_hook_alter('alterOrderData', $order_data, $context);
```

## API Reference

### `class_hook_implements($hook, $reset = FALSE)`
Returns an ordered array of class names that implement the given hook method.
* **`$hook`** *(string)*: The static method name to search for.
* **`$reset`** *(bool, optional)*: Set to `TRUE` to clear both the static and persistent (`cache_bootstrap`) caches and rebuild the registry.
* **Returns:** `string[]` — List of implementing class names.

### `class_hook_invoke_all($hook, ...)`
Invokes a static hook method on all implementing classes and merges their return values (mirroring `module_invoke_all()`).
* **`$hook`** *(string)*: The static method name to invoke.
* **`...`** *(mixed, optional)*: Additional arguments to pass to each implementing method.
* **Returns:** `array` — Recursively merged return values from all implementations.

### `class_hook_alter($hook, &$data, &$context1 = NULL, &$context2 = NULL)`
Passes `$data` (and up to two optional context variables) by reference to all implementing classes for in-place modification (mirroring `drupal_alter()`).
* **`$hook`** *(string)*: The static method name to invoke.
* **`&$data`** *(mixed)*: The data to be altered.
* **`&$context1`** *(mixed, optional)*: Additional context variable.
* **`&$context2`** *(mixed, optional)*: Additional context variable.


## Caching & Maintenance

* **Automatic Cache Clearing:** Discovery results are stored in the `cache_bootstrap` bin. Running `drush cc all` or clearing caches via the Drupal UI (`/admin/config/development/performance`) will automatically clear the class hook cache.
* **Programmatic Cache Reset:** When enabling or disabling modules programmatically, reset the cache inside `hook_modules_enabled()` and `hook_modules_disabled()`:
  ```php
  function my_dispatcher_modules_enabled($modules) {
    class_hook_implements(NULL, TRUE);
  }

  function my_dispatcher_modules_disabled($modules) {
    class_hook_implements(NULL, TRUE);
  }
  ```
* **Adding New Files:** Whenever you add a new `.class.inc` entry to a module's `.info` file, clear Drupal's caches so both Drupal's class registry and the Class Hook Dispatcher pick up the new class.
