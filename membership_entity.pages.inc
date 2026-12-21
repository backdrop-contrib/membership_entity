<?php

/**
 * @file
 * Page callbacks for membership entities.
 */

/**
 * Form builder: membership settings form.
 */
function membership_entity_settings_form($form, &$form_state, $data = array()) {
  $form['#attached'] = array(
    'css' => array(backdrop_get_path('module', 'membership_entity') . '/css/membership_entity_admin.css'),
  );

  if (empty($data)) {
    $data = membership_entity_get_bundle_settings();
  }
  $form['#data'] = $data;

  $form['membership_settings'] = array(
    '#type' => 'fieldset',
    '#title' => t('Membership options'),
    '#collapsible' => TRUE,
    '#collapsed' => FALSE,
  );

  $member_id_plugins = membership_entity_get_member_id();
  $options = array();
  foreach ($member_id_plugins as $id => $plugin) {
    $options[$id] = '<div class="membership-entity-radio-label">' . check_plain($plugin['title']) . '<br /><small>' . check_plain($plugin['description']) . '</small></div>';
  }
  $wrapper_id = 'membership-entity-settings-wrapper';

  $default_format = !empty($form_state['membership_entity']['member_id_format']) ? $form_state['membership_entity']['member_id_format'] : $data['member_id_format'];
  $form['membership_settings']['member_id_format'] = array(
    '#type' => 'radios',
    '#title' => t('@label format', array('@label' => membership_entity_member_id_label())),
    '#options' => $options,
    '#default_value' => $default_format,
    '#required' => TRUE,
    '#element_validate' => array('membership_entity_member_id_format_validate'),
    '#limit_validation_errors' => array(),
    '#ajax' => array(
      'callback' => 'membership_entity_settings_ajax',
      'wrapper' => $wrapper_id,
      'effect' => 'fade',
    ),
  );

  $form['membership_settings']['member_id_settings'] = array(
    '#type' => 'container',
    '#tree' => TRUE,
    '#element_validate' => array('membership_entity_member_id_settings_validate'),
    '#attributes' => array(
      'id' => $wrapper_id,
      'class' => array('membership-entity-member-id-settings'),
    ),
  );

  $handler = _membership_entity_member_id_get_instance($default_format, $data['member_id_settings']);
  $settings_form = $handler->settingsForm($form_state);
  if (!empty($settings_form)) {
    $form['membership_settings']['member_id_settings']['#type'] = 'fieldset';
    $form['membership_settings']['member_id_settings']['#title'] = t('@label settings', array('@label' => membership_entity_member_id_label()));
    $form['membership_settings']['member_id_settings'] += $settings_form;
  }

  $form['membership_settings']['member_id_submit'] = array(
    '#type' => 'submit',
    '#name' => 'member_id_submit',
    '#value' => t('Change plugin'),
    '#limit_validation_errors' => array(),
    '#attributes' => array('class' => array('js-hide')),
    '#submit' => array('membership_entity_settings_ajax_submit'),
  );

  $form['user_settings'] = array(
    '#type' => 'fieldset',
    '#title' => t('Member options'),
    '#collapsible' => TRUE,
    '#collapsed' => FALSE,
  );

  $roles = user_roles(TRUE);
  $form['user_settings']['primary_role'] = array(
    '#title' => t('Primary member role'),
    '#type' => 'select',
    '#options' => $roles,
    '#default_value' => $data['primary_role'],
    '#required' => TRUE,
    '#description' => t('Select the role that will be assigned to the primary member when the membership is active.'),
  );

  $form['user_settings']['show_on_profile'] = array(
    '#type' => 'checkbox',
    '#title' => t('Display membership information on the user profile.'),
    '#default_value' => $data['show_on_profile'],
  );

  $form['user_settings']['multiple_memberships'] = array(
    '#type' => 'checkbox',
    '#title' => t('One person may hold more than one of these at once'),
    '#default_value' => !empty($data['multiple_memberships']),
    '#description' => t('Leave this off for an ordinary subscription, where holding two at the same time makes no sense. Turn it on where somebody can genuinely belong to more than one at once — a member of two affiliated associations, or of two branches.'),
  );

  $form['rejoining'] = array(
    '#type' => 'fieldset',
    '#title' => t('Rejoining'),
    '#collapsible' => TRUE,
    '#collapsed' => TRUE,
    '#description' => t('What happens when somebody who has lapsed comes back.'),
  );

  $form['rejoining']['rejoin_policy'] = array(
    '#type' => 'radios',
    '#title' => t('When a lapsed member rejoins'),
    '#options' => array(
      'reinstate' => t('Give them their old membership back'),
      'new' => t('Give them a new membership'),
    ),
    '#default_value' => isset($data['rejoin_policy']) ? $data['rejoin_policy'] : 'reinstate',
    '#description' => t('Reinstating keeps the member number they had, along with their joining date and their whole term history — the gap simply shows in it, which is usually what an organisation wants to be able to see. Issuing a new membership starts them again with a new number, and leaves the old record in place as history.<br />A member number can only belong to one membership, so keeping the number and starting a new record are not both possible.'),
  );

  $form['retention'] = array(
    '#type' => 'fieldset',
    '#title' => t('Keeping records'),
    '#collapsible' => TRUE,
    '#collapsed' => TRUE,
  );

  $form['retention']['retention_period'] = array(
    '#type' => 'select',
    '#title' => t('Keep a lapsed membership for'),
    '#options' => membership_entity_retention_periods(),
    '#default_value' => isset($data['retention_period']) ? $data['retention_period'] : '1 year',
    '#description' => t('How long a membership of this type is kept after it lapses. A year suits an organisation that chases a lapsed member once or twice and then lets them go. Choose longer where a membership record is also an insurance or audit record — a block insurance scheme, for instance, usually has to be evidenced for years afterwards.<br />Nothing is ever deleted automatically. This decides when an administrator is <em>allowed</em> to delete, and stops a record being lost as a side effect of deleting the member\'s user account.'),
  );


  // Secondary members are on the way out. Sub-members do everything they did
  // and give the person a record of their own, so the settings are gathered
  // here, out of the way, rather than sitting among the ones still worth
  // reaching for. Nothing is removed: a site already using them must be able to
  // see and change what it has.
  $in_use = ((int) $data['cardinality']) !== 1;

  $form['secondary_settings'] = array(
    '#type' => 'fieldset',
    '#title' => t('Secondary members (deprecated)'),
    '#collapsible' => TRUE,
    '#collapsed' => !$in_use,
    '#description' => t('A secondary member shares one membership with the primary member. They hold a user account and a role, but no member id, fields, terms, renewal or page of their own, and nothing can be recorded against them individually. <strong>Prefer sub-members</strong>, under "Sub-members" below: a sub-member has their own membership record and everything that comes with it, and can still be paid for by the membership above them.'),
  );

  if ($in_use) {
    $form['secondary_settings']['deprecated'] = array(
      '#type' => 'markup',
      '#markup' => '<div class="messages warning">' . t('This membership type still allows secondary members. To move away from them, give each secondary member their own membership with its "Belongs to" set to this one, then set the number below to 1. Existing secondary members are never removed automatically, and they keep their role until they are cleared from the membership form.') . '</div>',
      '#weight' => -1,
    );
  }

  $form['secondary_settings']['cardinality'] = array(
    '#type' => 'select',
    '#title' => t('Number of users sharing one membership'),
    '#options' => array(
      FIELD_CARDINALITY_UNLIMITED => t('Unlimited'),
      // Spelled out because this doubles as the switch that turns secondary
      // members off, and "1" alone does not read that way.
      '1' => t('1 — primary member only, no secondary members'),
      '2' => t('2'),
      '3' => t('3'),
      '4' => t('4'),
      '5' => t('5'),
      '6' => t('6'),
      '7' => t('7'),
      '8' => t('8'),
      '9' => t('9'),
      '10' => t('10'),
    ),
    '#default_value' => $data['cardinality'],
    '#description' => t('How many user accounts may share a single membership of this type, counting the primary member. 1 — the default — removes secondary members from the membership form altogether.'),
  );

  $form['secondary_settings']['secondary_role'] = array(
    '#title' => t('Secondary member role'),
    '#type' => 'select',
    '#options' => array('primary' => 'Same as primary member') + $roles,
    '#default_value' => ($data['secondary_role'] == $data['primary_role']) ? 'primary' : $data['secondary_role'],
    '#description' => t('Select the role that will be assigned to secondary members when the membership is active.'),
    '#states' => array(
      'invisible' => array(
        ':input[name="cardinality"]' => array('value' => '1'),
      ),
    ),
  );

  $form['secondary_settings']['all_edit'] = array(
    '#type' => 'checkbox',
    '#title' => t('Allow secondary members to edit the membership.'),
    '#default_value' => $data['all_edit'],
    '#description' => t('If not checked, only the primary member will be able to edit membership fields.'),
    '#states' => array(
      'invisible' => array(
        ':input[name="cardinality"]' => array('value' => '1'),
      ),
    ),
  );

  $form['#validate'][] = 'membership_entity_settings_form_validate';
  $form['actions'] = array('#type' => 'actions');
  $form['actions']['submit'] = array(
    '#type' => 'submit',
    '#value' => t('Save configuration'),
    '#submit' => array('membership_entity_settings_form_submit'),
  );

  // Allow other modules to add settings to the form.
  backdrop_alter('membership_entity_settings', $form, $form_state, $data);
  return $form;
}

/**
 * Settings that apply across every membership type.
 *
 * @see membership_entity_menu()
 */
function membership_entity_global_settings_form($form, &$form_state) {
  $config = config('membership_entity.settings');

  $form['pages'] = array(
    '#type' => 'fieldset',
    '#title' => t('Join and renew pages'),
    '#description' => t('The built-in join and renew forms create memberships and terms without taking payment. To send members somewhere that does, such as a shop product, enter its path here. The Join and Renew links, and every page under them, then redirect there.'),
  );

  $form['pages']['join_path'] = array(
    '#type' => 'textfield',
    '#title' => t('Join page'),
    '#default_value' => $config->get('join_path'),
    '#description' => t('Replaces %path. A site path such as %example, or a full URL. Leave empty to use the built-in form.', array(
      '%path' => 'user/join',
      '%example' => 'membership-application',
    )),
  );

  $form['pages']['renew_path'] = array(
    '#type' => 'textfield',
    '#title' => t('Renew page'),
    '#default_value' => $config->get('renew_path'),
    '#description' => t('Replaces %path and each membership\'s Renew link. Users with %permission still reach the renew form from the membership itself, to record renewals paid offline. Leave empty to use the built-in form.', array(
      '%path' => 'user/renew',
      '%permission' => t('Administer membership terms'),
    )),
  );

  // One sequence for the whole site. The membership type is recorded on each
  // membership, so the number does not need to carry it, and per-type ranges
  // only run into each other.
  $highest = MembershipEntityNumericMemberId::highestInUse();
  $last = state_get('membership_entity_next_member_id', 0);
  $form['numbers'] = array(
    '#type' => 'fieldset',
    '#title' => t('Membership numbers'),
    '#description' => t('The number every membership is given. The starting number is for membership types using the %format format, which all share one sequence.', array(
      '%format' => t('Numeric ID'),
    )),
  );

  $form['numbers']['member_id_label'] = array(
    '#type' => 'textfield',
    '#title' => t('Label'),
    '#description' => t('What this site calls the number every membership is given, on forms, pages and in Views. Leave empty for %default. Where associations keep their own numbers as well, a label such as "Site membership number" tells the two apart.', array(
      '%default' => t('Membership number'),
    )),
    '#default_value' => (string) $config->get('member_id_label'),
    '#maxlength' => 64,
  );

  $form['numbers']['member_id_start'] = array(
    '#type' => 'number',
    '#title' => t('Number new memberships from'),
    '#description' => t('Optional. New memberships are numbered from here. Without it they carry on above the highest number in use, never into gaps below it. Useful after importing members, so that everyone who joined on this site is recognisable by number. Once numbers above it have been issued, new ones carry on above those. The highest number in use is %highest; the last number issued here was %last.', array(
      '%highest' => $highest ? $highest : t('none'),
      '%last' => $last ? $last : t('none'),
    )),
    '#min' => 1,
    '#default_value' => $config->get('member_id_start') ? $config->get('member_id_start') : '',
  );

  // Somebody adding a member should not have to invent a username for them.
  // Only the fields on the registration form are on the membership form, so
  // only those have a value when the name is built: they are the ones listed.
  $tokens = array();
  foreach (_membership_entity_registration_fields() as $field_name => $label) {
    $tokens[] = '<code>[user:' . $field_name . ']</code> ' . check_plain($label);
  }
  $form['new_accounts'] = array(
    '#type' => 'fieldset',
    '#title' => t('Accounts created on the membership form'),
  );
  $form['new_accounts']['new_account_username'] = array(
    '#type' => 'textfield',
    '#title' => t('Username pattern'),
    '#default_value' => $config->get('new_account_username'),
    '#maxlength' => 255,
    '#description' => t('How the username is made when a membership is added for someone new, for example %example. A number is added if it is taken. Left empty, or where the pattern gives nothing, the part of the e-mail address before the @ is used.', array(
      '%example' => '[user:field_first_name] [user:field_last_name]',
    )) . ($tokens
      ? '<br />' . t('Fields on the registration form, which the membership form shows:') . '<br />' . implode('<br />', $tokens)
      : '<br />' . t('No user fields are on the registration form, so only the e-mail address is available. Tick "Display on user registration form" on a user field to offer it here.'))
      . '<br />' . theme('token_tree_link', array('token_types' => array('user'))),
  );

  $form['actions'] = array('#type' => 'actions');
  $form['actions']['submit'] = array(
    '#type' => 'submit',
    '#value' => t('Save configuration'),
  );

  return $form;
}

/**
 * Validate handler for the global settings form.
 *
 * @see membership_entity_global_settings_form()
 */
function membership_entity_global_settings_form_validate($form, &$form_state) {
  foreach (array('join_path' => 'user/join', 'renew_path' => 'user/renew') as $key => $own_path) {
    $path = trim($form_state['values'][$key]);
    if ($path === '' || url_is_external($path)) {
      continue;
    }
    $normal = backdrop_get_normal_path($path);
    if (!backdrop_valid_path($normal)) {
      form_set_error($key, t('%path is not a page on this site.', array('%path' => $path)));
    }
    // Pointing a page at itself, or below itself, would redirect for ever.
    elseif (preg_match('#^(user/join|user/renew)(/|$)#', $normal)) {
      form_set_error($key, t('%path would redirect to itself.', array('%path' => $path)));
    }
  }

  // A new start at or below numbers already issued would not be where new
  // members begin, which defeats the point of choosing one. An unchanged start
  // is fine: once the sequence has passed it, it has done its job.
  // A field missing from the registration form is never on the membership
  // form either, so its token would always come out empty.
  $pattern = trim($form_state['values']['new_account_username']);
  if ($pattern !== '' && preg_match_all('/\[user:(field_[a-z0-9_]+)\]/', $pattern, $matches)) {
    $available = _membership_entity_registration_fields();
    foreach (array_unique($matches[1]) as $field_name) {
      if (!isset($available[$field_name])) {
        form_set_error('new_account_username', t('%token would always be empty: that field is not on the registration form. Tick "Display on user registration form" on it, or use another field.', array(
          '%token' => '[user:' . $field_name . ']',
        )));
      }
    }
  }

  $start = trim($form_state['values']['member_id_start']);
  $current = (string) config_get('membership_entity.settings', 'member_id_start');
  $highest = MembershipEntityNumericMemberId::highestInUse();
  if ($start !== '' && $start !== $current && (int) $start <= $highest) {
    form_set_error('member_id_start', t('Numbers up to %highest are already in use. Choose a higher starting number, or leave it empty.', array(
      '%highest' => $highest,
    )));
  }
}

/**
 * Submit handler for the global settings form.
 *
 * @see membership_entity_global_settings_form()
 */
function membership_entity_global_settings_form_submit($form, &$form_state) {
  config('membership_entity.settings')
    ->set('join_path', trim($form_state['values']['join_path']))
    ->set('renew_path', trim($form_state['values']['renew_path']))
    ->set('member_id_start', trim($form_state['values']['member_id_start']))
    ->set('member_id_label', trim($form_state['values']['member_id_label']))
    ->set('new_account_username', trim($form_state['values']['new_account_username']))
    ->save();

  // The label is cached in the entity property info and the Views data.
  if ($form['numbers']['member_id_label']['#default_value'] !== trim($form_state['values']['member_id_label'])) {
    cache_clear_all('entity_property_info:', 'cache', TRUE);
    if (module_exists('views')) {
      // Views keeps its table data in the 'views' bin (views_cache_get()).
      cache('views')->flush();
    }
  }

  backdrop_set_message(t('The configuration options have been saved.'));
}

/**
 * Element validate callback for the member id format.
 */
function membership_entity_member_id_format_validate(&$element, &$form_state, $form) {
  $trigger = $form_state['triggering_element'];
  if ($trigger['#name'] == 'member_id_format') {
    $form_state['membership_entity']['member_id_format'] = $trigger['#value'];
  }
}

/**
 * Element validate callback or member id settings.
 */
function membership_entity_member_id_settings_validate(&$element, &$form_state, $form) {
  $values = $form_state['values'];
  if ($instance = _membership_entity_member_id_get_instance($values['member_id_format'], $values['member_id_settings'])) {
    $instance->validateSettings($element, $form_state);
  }
}

/**
 * Ajax callback for the settings form.
 */
function membership_entity_settings_ajax($form, &$form_state) {
  return $form['membership_settings']['member_id_settings'];
}

/**
 * Ajax callback for the settings form.
 */
function membership_entity_settings_ajax_submit($form, &$form_state) {
  $form_state['rebuild'] = TRUE;
}

/**
 * Validate handler for the settings form.
 */
function membership_entity_settings_form_validate($form, &$form_state) {
  $values = &$form_state['values'];
  if (isset($values['secondary_role']) && $values['secondary_role'] == 'primary') {
    form_set_value($form['secondary_settings']['secondary_role'], $values['primary_role'], $form_state);
  }

  // Make sure member_id_settings are set even if the chosen plugin does not
  // define a settings form.
  if (empty($values['member_id_settings'])) {
    $values['member_id_settings'] = array();
  }
}

/**
 * Form submission handler for membership_entity_settings_form().
 */
function membership_entity_settings_form_submit($form, &$form_state) {
  // Remove extra fields and save the values.
  form_state_values_clean($form_state);
  config_set('membership_entity.settings', 'membership_entity_settings', $form_state['values']);
  backdrop_set_message(t('The configuration options have been saved'));
}

/**
 * Menu callback: Edit a membership.
 */
function membership_entity_edit($membership) {
  backdrop_set_title(t('Edit membership: @id', array('@id' => $membership->member_id)));
  return backdrop_get_form('membership_entity_edit_form', $membership);
}

/**
 * Form builder to create/edit membership entities.
 *
 * @see membership_entity_form_validate()
 * @see membership_entity_form_submit()
 */
function membership_entity_edit_form($form, &$form_state, $membership = NULL, $type = 'membership') {
  if (empty($membership)) {
    $membership = membership_entity_create(array('type' => $type));
  }

  $form['#attributes']['class'][] = 'membership-entity-edit-form';
  if (!empty($membership->type)) {
    $form['#attributes']['class'][] = 'membership-entity-' . $membership->type . '-edit-form';
  }

  // Add the membership entity form fields.
  $form['#membership_entity'] = $membership;
  $form['#bundle_settings'] = membership_entity_get_bundle_settings($membership->type);
  // A membership type whose settings have never been saved works with the
  // defaults from hook_membership_entity_bundle_settings_defaults(). Point
  // the people who can change them at the settings page, once, when the form
  // first loads.
  if (empty($form['#bundle_settings']['status']) && empty($form_state['input'])) {
    $settings_path = "admin/memberships/types/manage/$membership->type";
    $settings_item = menu_get_item($settings_path);
    if ($settings_item && $settings_item['access']) {
      $message = t('Membership type %type is using the default settings. <a href="!url">Review its settings</a> to choose member roles, member numbers and more.', array(
        '%type' => $membership->type,
        '!url' => url($settings_path),
      ));
      if (module_exists('membership_entity_term')) {
        $message .= ' ' . t('Until then, terms are one year long.');
      }
      backdrop_set_message($message);
    }
  }

  membership_entity_form($form, $form_state);
  $form['#validate'][] = 'membership_entity_form_validate';

  // Add the buttons.
  $form['actions'] = array(
    '#type' => 'actions',
    '#weight' => 9999,
    'submit' => array(
      '#type' => 'submit',
      '#value' => t('Save'),
      '#submit' => array('membership_entity_edit_form_submit'),
    ),
  );

  // The account has to exist before the membership that hangs on it is saved.
  if (isset($form['membership']['new_account'])) {
    array_unshift($form['actions']['submit']['#submit'], 'membership_entity_create_member_account_submit');
  }

  if (!empty($membership->mid) && membership_entity_access('delete', $membership)) {
    $form['actions']['delete'] = array(
      '#type' => 'submit',
      '#value' => t('Delete'),
      '#limit_validation_errors' => array(),
      '#submit' => array('membership_entity_edit_form_delete'),
    );
  }

  // Add type specific submit handlers.
  if (function_exists($membership->type . '_membership_entity_edit_form_submit')) {
    $form['#submit'][] = $membership->type . '_membership_entity_edit_form_submit';
  }

  return $form;
}

/**
 * Page callback: the join form, or a redirect for somebody coming back.
 *
 * A lapsed member rejoining is not filling in a new membership — they already
 * have one, with their number, their joining date and their whole history on
 * it. Reinstating them is renewing that record, so send them to the renew form
 * rather than building a second membership beside the first.
 *
 * @param string $bundle
 *   The membership type being joined.
 *
 * @return array
 *   The join form.
 */
function membership_entity_join_page($bundle = 'membership') {
  if (user_is_logged_in() && $reinstate = membership_entity_membership_to_reinstate($GLOBALS['user'], $bundle)) {
    if (membership_entity_term_access_renew($reinstate)) {
      backdrop_set_message(t('Welcome back. You already hold membership @member_id, so renewing it here keeps your membership number and your history rather than starting you again.', array(
        '@member_id' => $reinstate->member_id,
      )));
      backdrop_goto('membership/' . $reinstate->mid . '/renew');
    }
  }

  return backdrop_get_form('membership_entity_join_form', $bundle);
}

/**
 * Form builder for the join form.
 */
function membership_entity_join_form($form, &$form_state, $bundle = 'membership') {
  $form['#attributes']['class'][] = 'membership-entity-join-form';

  $form['#membership_entity'] = membership_entity_create(array(
    'uid' => $GLOBALS['user']->uid,
    'type' => $bundle,
  ));

  $form['#bundle_settings'] = membership_entity_get_bundle_settings($bundle);
  if (empty($form['#bundle_settings'])) {
    return '';
  }

  membership_entity_form($form, $form_state);
  $form['#validate'][] = 'membership_entity_form_validate';

  // Hide fields where the 'membership_entity_join_form' setting is turned off.
  foreach (field_info_instances('membership_entity', $bundle) as $field_name => $instance) {
    if (empty($instance['settings']['membership_entity_join_form'])) {
      $form[$field_name]['#access'] = FALSE;
    }
  }

  // Design decision: Do not allow secondary members during a new join.
  // Secondary members may be added after the primary member is verified via
  // email or payment.
  if (isset($form['membership']['secondary_members'])) {
    $form['membership']['secondary_members']['#access'] = FALSE;
  }

  $form['actions'] = array(
    '#type' => 'actions',
    '#weight' => 9999,
    'submit' => array(
      '#type' => 'submit',
      '#value' => t('Join'),
      '#submit' => array('membership_entity_edit_form_submit'),
    ),
  );

  // Add the registration form for anonymous users.
  if (!user_is_logged_in()) {
    // Build an empty user entity to register into, exactly as core's
    // user_register_form() does. backdrop_anonymous_user() returns an
    // AnonymousUser, which core defines as "not an entity ... it cannot be
    // saved to the database" and which has no save() method at all, so the
    // submit handler could never have created an account from it.
    $form['#user'] = entity_create('user', array());

    $form['user'] = array(
      '#type' => 'container',
      '#parents' => array('user'),
      '#tree' => TRUE,
      '#pre_render' => array('_membership_entity_extra_fields_pre_render'),
      '#weight' => -10,
      '#attributes' => array(
        'class' => array(
          'user-info-from-cookie',
          'membership-entity-user-info',
        ),
      ),
      '#attached' => array(
        'library' => array(
          array('system', 'jquery.cookie'),
        ),
      ),
    );

    $form['user']['login'] = array(
      '#prefix' => '<p>',
      '#suffix' => '</p>',
      '#markup' => t('Click <a href="@url">here to log in</a> if you already have an account.', array(
        '@url' => url('user/login', array('query' => backdrop_get_destination())),
      )),
      '#weight' => -9999,
    );

    // Start with the default user account fields.
    form_load_include($form_state, 'inc', 'membership_entity', 'membership_entity.user_register');
    membership_entity_user_account_form($form, $form_state);

    // Attach field widgets, and hide the ones where the 'user_register_form'
    // setting is not on. No language argument: entity_language() is a Drupal 7
    // Entity API function that Backdrop does not provide, and field_attach_form()
    // resolves the language itself when none is given.
    field_attach_form('user', $form['#user'], $form['user'], $form_state);
    foreach (field_info_instances('user', 'user') as $field_name => $instance) {
      if (empty($instance['settings']['user_register_form'])) {
        $form['user'][$field_name]['#access'] = FALSE;
      }
    }

    // User account validate handlers need to run first.
    array_unshift($form['#validate'], 'membership_entity_user_join_register_validate');
    array_unshift($form['#validate'], 'membership_entity_user_account_form_validate');

    // User account submit handler needs to run first.
    array_unshift($form['actions']['submit']['#submit'], 'membership_entity_user_join_register_submit');
  }

  return $form;
}

/**
 * Helper to add default and field api membership entity fields.
 */
function membership_entity_form(&$form, &$form_state) {
  $membership = $form['#membership_entity'];
  $bundle_settings = $form['#bundle_settings'];

  $form['#entity_type'] = 'membership_entity';
  $form['#bundle'] = $membership->type;
  $form['#membership_entity_form'] = TRUE;

  // Basic information. 'created' is not here: it is offered as a date below,
  // since the joining date is a fact about the membership rather than a
  // timestamp nobody should touch.
  foreach (array('mid', 'type', 'entity_type') as $key) {
    $form[$key] = array(
      '#type' => 'value',
      '#value' => isset($membership->{$key}) ? $membership->{$key} : NULL,
    );
  }
  $form['changed'] = array(
    '#type' => 'hidden',
    '#default_value' => isset($membership->changed) ? $membership->changed : NULL,
  );

  $form['membership'] = array(
    '#type' => 'container',
    '#attributes' => array(
      'class' => array('membership-entity-membership-info'),
    ),
  );

  if (!empty($membership->member_id)) {
    if (user_access('administer memberships')) {
      $schema = backdrop_get_schema('membership_entity');
      $form['membership']['member_id'] = array(
        '#type' => 'textfield',
        // The site's own identifier, from one sequence shared by every
        // membership type, so unique across the site. It cannot express
        // "association A's member 001": that belongs in a field with the
        // "This field is a membership number" setting, scoped per parent.
        // The label is the site's choice (issue #26).
        '#title' => check_plain(membership_entity_member_id_label()),
        '#description' => t('The number the site gives every membership, unique across all membership types. Where an association keeps its own numbers, record those in a field marked as a membership number, which is scoped per association and may repeat between them.'),
        '#default_value' => $membership->member_id,
        '#required' => TRUE,
        '#maxlength' => $schema['fields']['member_id']['length'],
      );
    }
    else {
      $form['membership']['member_id'] = array(
        '#type' => 'value',
        '#value' => $membership->member_id,
      );

      $form['membership']['member_id_display'] = array(
        '#type' => 'markup',
        '#markup' => t('@label: %id', array('@label' => membership_entity_member_id_label(), '%id' => $membership->member_id)),
      );
    }
  }

  // Somebody being added to a household or an association very often has no
  // account yet, and until now there was no way to give them one from here:
  // both member selects match existing accounts only. Offer to create it.
  $may_create_account = membership_entity_may_create_member_account($membership);
  $may_choose_account = user_access('administer memberships');

  // Someone who may add members beneath one membership but not administer
  // memberships (an association secretary) may still name a person who has an
  // account: one of that membership's own people, or anyone by their exact
  // e-mail address. See _membership_entity_scoped_resolve().
  $scoped_parent = FALSE;
  if (!$may_choose_account && $may_create_account && !empty($membership->pid) && empty($membership->mid)) {
    $scoped_parent = membership_entity_load($membership->pid);
  }
  $form['#membership_entity_scoped_parent'] = $scoped_parent;
  $may_choose = $may_choose_account || $scoped_parent;

  if ($may_create_account && $may_choose) {
    $form['membership']['member_source'] = array(
      '#type' => 'radios',
      '#title' => t('Primary member'),
      '#options' => array(
        'existing' => $scoped_parent ? t('Someone who already has an account') : t('An existing user account'),
        'new' => t('Someone new — create their account now'),
      ),
      // Arriving from a parent's "Add sub-member" action means adding somebody
      // to a household or an association, and most of those people have no
      // account yet — that is the case the whole feature exists for. Start on
      // the branch they are most likely to want. The generic add form, where an
      // administrator is usually recording a membership for somebody who has
      // already registered, still starts on the existing account.
      '#default_value' => !empty($membership->pid) ? 'new' : 'existing',
      '#weight' => -1,
    );
  }

  $form['membership']['uid'] = array(
    '#type' => 'membership_entity_member_select',
    '#title' => t('Primary member'),
    '#access' => (bool) $may_choose,
    // Where creating an account is on offer this field may legitimately be left
    // empty, so requiredness is judged in the validate handler instead. Marking
    // it #required would reject the form before the choice is even read: an
    // element's required check runs while validation descends through the form,
    // ahead of every form level handler.
    '#required' => !$may_create_account,
    '#default_value' => !empty($membership->uid) ? array($membership->uid) : array(),
    // Search by name, e-mail or registration field rather than by the start
    // of the username, and show who was chosen.
    '#autocomplete_path' => 'membership/member-autocomplete',
    '#member_summary' => TRUE,
    '#member_summary_url' => 'membership/member-summary',
    // An exact e-mail address resolves too, as well as a username.
    '#resolve_mail' => TRUE,
  );
  if ($scoped_parent) {
    $form['membership']['uid']['#autocomplete_path'] = 'membership/' . $scoped_parent->mid . '/member-autocomplete';
    $form['membership']['uid']['#member_summary_url'] = 'membership/' . $scoped_parent->mid . '/member-summary';
    $form['membership']['uid']['#description'] = t('Search the members of %parent, or enter the full e-mail address of someone who has an account.', array(
      '%parent' => membership_entity_parent_label($scoped_parent->mid),
    ));
  }

  if ($may_create_account) {
    if ($may_choose) {
      // The member select is a composite element that renders no wrapper of its
      // own, and backdrop_process_states() registers a state against the
      // element's HTML id — so without a tag carrying that id there is nothing
      // for the JavaScript to show or hide, and the field stays on screen
      // whichever branch is chosen. A container gives it one.
      //
      // The class is not decoration. states.js hides an element by walking UP
      // from it to the nearest '.form-item, .form-submit, .form-wrapper'
      // (core/misc/states.js ~530), and theme_container() only adds
      // 'form-wrapper' automatically to elements whose #type is literally
      // 'container' (core/includes/form.inc ~3704). A bare wrapper round this
      // element therefore matches nothing, and the walk carries on up to the
      // whole membership container — so hiding this one field hid every field
      // on the form.
      $form['membership']['uid']['#theme_wrappers'] = array('container');
      $form['membership']['uid']['#attributes'] = array(
        'class' => array('form-wrapper', 'membership-entity-existing-account'),
      );
      $form['membership']['uid']['#states'] = array(
        'visible' => array(
          ':input[name="member_source"]' => array('value' => 'existing'),
        ),
      );

      // The radios above are the label for this choice, and the field's own
      // "Select an existing account" labels the input. A third heading in
      // between just repeats them.
      $form['membership']['uid']['#title'] = '';
    }

    _membership_entity_new_account_elements($form, $form_state, (bool) $may_choose);
  }

  $cardinality = (int) $bundle_settings['cardinality'];
  $allows_secondary = ($cardinality > 1 || $cardinality == FIELD_CARDINALITY_UNLIMITED);

  // A membership can still be holding secondary members after its type has been
  // set back to one user — the rows survive, and the controller keeps granting
  // them the secondary role from them. Keep the field on screen in that case,
  // sized so they can only be removed, or they would be invisible and
  // unremovable while still carrying access.
  // Only ever on an edit form. Secondary members are deprecated, so there is no
  // reason to offer them on a membership being created, and a membership being
  // created has none to show — leaving nothing but the notice telling the
  // person not to use the thing they are being offered.
  $existing_secondary = count($membership->secondary_members);
  if (!empty($membership->mid) && ($allows_secondary || $existing_secondary)) {
    $form['membership']['secondary_members'] = array(
      '#type' => 'membership_entity_member_select',
      '#title' => format_plural($cardinality, t('Secondary member'), t('Secondary members')),
      // Administrators only, for the same reason the primary member select is.
      // The field matches against every account on the site, so offering it to
      // a household head or an association secretary would let them search the
      // whole membership — including other associations' members — and attach
      // any of them to a membership, granting site access with it. Neither is
      // theirs to do. Their own way of adding somebody is the sub-member form,
      // which creates that person's account rather than finding one.
      '#access' => user_access('administer memberships'),
      '#cardinality' => $allows_secondary
        ? (($cardinality == FIELD_CARDINALITY_UNLIMITED) ? $cardinality : $cardinality - 1)
        : $existing_secondary,
      '#default_value' => $membership->secondary_members,
      // Spelled out because the site has two ways to attach people and they are
      // easily confused. Someone added here shares this one membership and has
      // no record of their own; someone who needs their own membership id,
      // fields or renewal is a sub-member, added by creating a membership for
      // them and setting its "Belongs to" to this one.
      '#description' => $allows_secondary
        ? t('<strong>Deprecated — prefer sub-members.</strong> People added here share <em>this</em> membership. They do hold a user account and a role, but no membership record, member id, fields, terms or renewal of their own, so nothing can be recorded against them individually. To give someone their own record, add them as a sub-member instead: their account can be created at the same time, even if they have no e-mail address.')
        : t('This membership type no longer allows secondary members, but this membership still has @count. They continue to hold the secondary member role until removed here. Clear them, and give anyone who should keep access their own membership with its "Belongs to" set to this one.', array(
          '@count' => $existing_secondary,
        )),
    );

    if (!$allows_secondary) {
      $form['membership']['secondary_members']['#prefix'] = '<div class="messages warning">'
        . t('Secondary members are turned off for this membership type. The @count listed below are left over and should be removed.', array('@count' => $existing_secondary))
        . '</div>';
    }
  }

  // The date they first joined, which is not derivable from the terms: on this
  // site 23 of 68 imported memberships have a created date years earlier than
  // their earliest surviving term. Presented the way core presents a node's
  // authored-on date, because that is exactly what it is.
  $form['membership']['created'] = array(
    // html_date is core's HTML5 date input: a real date picker in the browser,
    // still typable for a date twenty years ago, and no dependency on the date
    // module — which the base module does not have and should not gain for
    // one field.
    '#type' => 'html_date',
    '#title' => t('Joined'),
    '#default_value' => !empty($membership->created) ? format_date($membership->created, 'custom', DATE_FORMAT_DATE) : '',
    '#description' => t('The date this membership began, which is not necessarily the date of its earliest recorded term. Leave it empty to use today.'),
    '#access' => user_access('administer memberships'),
    '#weight' => -5,
  );

  $form['membership']['status'] = array(
    '#type' => 'radios',
    '#title' => t('Status'),
    '#options' => membership_entity_get_status_list(),
    '#default_value' => $membership->status,
    '#required' => TRUE,
    '#access' => user_access('administer memberships'),
  );

  $form['membership']['no_contact'] = array(
    '#type' => 'checkbox',
    '#title' => t('Do not contact this member'),
    '#default_value' => !empty($membership->no_contact),
    '#description' => t('Stops everything the site would otherwise send them, renewal reminders included. Set it when a member has died, or has asked to be left alone. The record itself is kept — this is about not writing to them, not about ending their membership.'),
    '#access' => membership_entity_access('edit', $membership),
  );

  // Add field UI items.
  field_attach_form('membership_entity', $membership, $form, $form_state);

  // Allow other modules to alter the form.
  backdrop_alter('membership_entity_form', $form, $form_state, $membership);
}

/**
 * Build the fields for creating the primary member's account on this form.
 *
 * The account's own fields come first: whichever user fields the site shows on
 * its registration form ("Display on user registration form" on each field),
 * so a member's name, address and phone go in now rather than on a second
 * visit to the account. Then the e-mail address. The username is generated
 * from the name (see _membership_entity_new_account_name()); only someone who
 * may administer users is offered it, tucked away, to override.
 *
 * Roles, status and the password are not offered, because the person filling
 * this in may be an association secretary rather than a site administrator.
 * The account is created as an ordinary authenticated user with a random
 * password, and the member sets their own by asking for a new one.
 *
 * @param array $form
 *   The membership form, altered in place.
 * @param array $form_state
 *   The form state, which Field API keeps its widget state in.
 * @param bool $conditional
 *   Whether the fields are one branch of a choice, and so must be hidden until
 *   that branch is picked, rather than the only way to name the member.
 */
function _membership_entity_new_account_elements(&$form, &$form_state, $conditional) {
  $form['membership']['new_account'] = array(
    '#type' => 'container',
    '#tree' => TRUE,
    '#attributes' => array('class' => array('membership-entity-new-account')),
    // Runs after the children are validated and before any form level handler,
    // so the generated username is in place before membership_entity_postal
    // derives an address from it.
    '#element_validate' => array('_membership_entity_new_account_name_validate'),
  );
  if ($conditional) {
    $form['#after_build'][] = '_membership_entity_new_account_after_build';
  }

  // Shown only when the details entered match an existing account: see
  // _membership_entity_new_account_duplicates_after_build().
  $form['membership']['new_account']['not_duplicate'] = array(
    '#type' => 'checkbox',
    '#title' => t('This is a different person: create a new account'),
    '#weight' => -20,
    '#prefix' => '<div class="membership-entity-not-duplicate element-hidden">',
    '#suffix' => '</div>',
  );
  $form['#after_build'][] = '_membership_entity_new_account_duplicates_after_build';

  if ($conditional) {
    $form['membership']['new_account']['#states'] = array(
      'visible' => array(
        ':input[name="member_source"]' => array('value' => 'new'),
      ),
    );
  }
  else {
    $form['membership']['new_account']['#type'] = 'fieldset';
    $form['membership']['new_account']['#title'] = t('Primary member');
    $form['membership']['new_account']['#description'] = t('The person this membership is for. An account is created for them so that the membership has an owner.');
  }

  // The account's registration fields, in the order the site gave them. Their
  // values are kept apart under new_account[fields], so they cannot collide
  // with the membership's own fields of the same name.
  $form['membership']['new_account']['fields'] = array(
    '#parents' => array('new_account', 'fields'),
    '#weight' => 0,
  );
  // As core's user_register_form(): attach every user field, then hide those
  // the site does not show at registration.
  $stub = entity_create('user', array());
  field_attach_form('user', $stub, $form['membership']['new_account']['fields'], $form_state);
  foreach (field_info_instances('user', 'user') as $field_name => $instance) {
    if (empty($instance['settings']['user_register_form']) && isset($form['membership']['new_account']['fields'][$field_name])) {
      $form['membership']['new_account']['fields'][$field_name]['#access'] = FALSE;
    }
  }

  $form['membership']['new_account']['mail'] = array(
    '#type' => 'textfield',
    '#title' => t('E-mail address'),
    '#maxlength' => EMAIL_MAX_LENGTH,
    '#weight' => 50,
  );

  // Left blank, the username is made from the site's pattern. Only someone who
  // could edit it on the account anyway is offered it here, first, because it
  // is the account's identity.
  $form['membership']['new_account']['name'] = array(
    '#type' => 'textfield',
    '#title' => t('Username'),
    '#maxlength' => USERNAME_MAX_LENGTH,
    '#weight' => -10,
    '#access' => user_access('administer users'),
    '#description' => _membership_entity_new_account_name_help(),
    // Without access Form API still supplies the default, so the value is
    // always present, and empty means "generate one".
    '#default_value' => '',
  );
}

/**
 * Describe how a username left blank will be made.
 *
 * Names the pattern's fields by their labels, as the person filling in the form
 * knows them, rather than showing raw tokens, and links to where it is set for
 * those who may change it.
 *
 * @return string
 *   The description for the username field.
 */
function _membership_entity_new_account_name_help() {
  $pattern = trim((string) config_get('membership_entity.settings', 'new_account_username'));
  if ($pattern === '') {
    $help = t('Optional. Leave blank to use the part of the e-mail address before the @.');
  }
  else {
    $labels = array();
    foreach (field_info_instances('user', 'user') as $field_name => $instance) {
      $labels['[user:' . $field_name . ']'] = $instance['label'];
    }
    $labels['[user:mail]'] = t('E-mail address');
    $help = t('Optional. Leave blank to make it from: %pattern.', array('%pattern' => strtr($pattern, $labels)));
  }

  if (user_access('administer memberships')) {
    $help .= ' ' . t('<a href="!url">Change how usernames are made</a>.', array('!url' => url('admin/memberships/settings')));
  }
  return $help . ' ' . t('Spaces are allowed; punctuation is not allowed except for periods, hyphens, apostrophes, and underscores.');
}

/**
 * Element validate: settle the new account's username.
 *
 * A username the person entered is kept. Otherwise one is made from the
 * member's name with _membership_entity_new_account_name(). Runs only when the
 * account is actually being created.
 *
 * @param array $element
 *   The new_account container.
 * @param array $form_state
 *   The form state; new_account[name] is written back.
 */
function _membership_entity_new_account_name_validate($element, &$form_state) {
  if (!_membership_entity_creating_account($form_state)) {
    return;
  }

  $values = $form_state['values']['new_account'];
  if (trim((string) $values['name']) === '') {
    // The pattern's tokens read the account, so give an unsaved one the values
    // entered on the form.
    $account = entity_create('user', array('mail' => trim((string) $values['mail'])));
    if (isset($element['fields'])) {
      field_attach_submit('user', $account, $element['fields'], $form_state);
    }
    $form_state['values']['new_account']['name'] = _membership_entity_new_account_name($account);
  }
}

/**
 * The user fields shown on the registration form, and so on the membership
 * form when it creates an account.
 *
 * @return array
 *   Field labels, keyed by field name.
 */
function _membership_entity_registration_fields() {
  $fields = array();
  foreach (field_info_instances('user', 'user') as $field_name => $instance) {
    if (!empty($instance['settings']['user_register_form'])) {
      $fields[$field_name] = $instance['label'];
    }
  }
  return $fields;
}

/**
 * Make a unique username for a member whose account is being created.
 *
 * Built from the site's username pattern (Memberships > Settings), whose tokens
 * read the unsaved account. Where there is no pattern, or it gives nothing, the
 * part of the e-mail address before the @ is used, else "member". A number is
 * added when the name is taken: "John Smith", "John Smith 2".
 *
 * @param User $account
 *   The account about to be created, carrying the values from the form.
 *
 * @return string
 *   A username not yet in use.
 */
function _membership_entity_new_account_name(User $account) {
  $base = '';
  $pattern = trim((string) config_get('membership_entity.settings', 'new_account_username'));
  if ($pattern !== '') {
    // Unsanitised, because the result is stored and escaped where shown; field
    // tokens come back rendered, so strip any markup and decode entities.
    $base = token_replace($pattern, array('user' => $account), array('sanitize' => FALSE, 'clear' => TRUE));
    $base = html_entity_decode(strip_tags($base), ENT_QUOTES, 'UTF-8');
  }

  $mail = (string) $account->mail;
  if (trim($base) === '' && strpos($mail, '@')) {
    $base = substr($mail, 0, strpos($mail, '@'));
  }

  // Keep only what user_validate_name() accepts, and leave room for a suffix.
  $base = preg_replace('/\s+/u', ' ', $base);
  $base = trim(preg_replace("/[^\\p{L}\\p{N} .'_-]+/u", '', $base));
  $base = preg_replace('/ {2,}/', ' ', $base);
  $base = backdrop_substr($base === '' ? 'member' : $base, 0, USERNAME_MAX_LENGTH - 6);

  $name = $base;
  for ($i = 2; db_query_range('SELECT 1 FROM {users} WHERE name = :name', 0, 1, array(':name' => $name))->fetchField(); $i++) {
    $name = $base . ' ' . $i;
  }
  return $name;
}

/**
 * Validate the account being created for a new membership's primary member.
 *
 * Mirrors the checks core makes on the registration form. Nothing here relies
 * on #required, because the fields are one branch of a choice and the other
 * branch leaves them legitimately empty.
 *
 * @param array $form
 *   The membership form.
 * @param array $form_state
 *   The current state of the form, whose values are altered in place: the
 *   trimmed name and address are written back so the submit handler can use
 *   them. An address generated by membership_entity_postal arrives here already
 *   filled in, and is checked like any other.
 */
function _membership_entity_new_account_validate($form, &$form_state) {
  $values = $form_state['values']['new_account'];
  $element = $form['membership']['new_account'];

  $name = trim($values['name']);
  form_set_value($element['name'], $name, $form_state);

  if ($name === '') {
    form_set_error('new_account][name', t('Enter the new member\'s name, or a username for them.'));
  }
  elseif ($error = user_validate_name($name)) {
    form_set_error('new_account][name', $error);
  }
  elseif ((bool) db_query_range('SELECT uid FROM {users} WHERE name = :name', 0, 1, array(':name' => $name))->fetchField()) {
    form_set_error('new_account][name', t('The name %name is already taken.', array('%name' => $name)));
  }

  $mail = trim($values['mail']);
  form_set_value($element['mail'], $mail, $form_state);

  if ($mail === '') {
    form_set_error('new_account][mail', t('You must enter an e-mail address.'));
  }
  elseif (!valid_email_address($mail)) {
    form_set_error('new_account][mail', t('The e-mail address %mail is not valid.', array('%mail' => $mail)));
  }
  elseif ($existing_uid = db_query_range('SELECT uid FROM {users} WHERE mail = :mail', 0, 1, array(':mail' => $mail))->fetchField()) {
    if (user_access('administer memberships') && ($existing = user_load($existing_uid))) {
      form_set_error('new_account][mail', t('The e-mail address %mail is already registered, to %who. Choose "An existing user account" and search for them instead.', array(
        '%mail' => $mail,
        '%who' => user_format_name($existing),
      )));
    }
    else {
      form_set_error('new_account][mail', t('The e-mail address %mail is already registered.', array('%mail' => $mail)));
    }
  }

  // Somebody with the same name (or whatever the username is built from) may
  // already have an account. Not an error in itself - two people can share a
  // name - but it has to be confirmed rather than slipping through.
  if (!empty($form_state['membership_entity_duplicates']) && empty($values['not_duplicate'])) {
    form_set_error('new_account][not_duplicate', format_plural(count($form_state['membership_entity_duplicates']),
      'An account already exists for someone with these details. Check it is not the same person, then tick "This is a different person" to go ahead.',
      '@count accounts already exist for people with these details. Check none of them is the same person, then tick "This is a different person" to go ahead.'));
  }

  // The account's own fields, validated as core's registration form does.
  if (isset($element['fields'])) {
    field_attach_form_validate('user', entity_create('user', array()), $element['fields'], $form_state);
  }
}

/**
 * After build: user fields are only required when creating the account.
 *
 * A registration field the site marks required carries #required, which is
 * enforced while validation walks the form, before any handler can look at
 * which branch was chosen. So where an existing account was chosen, it is lifted
 * here, on the built form.
 *
 * @param array $form
 *   The built membership form.
 * @param array $form_state
 *   The form state.
 *
 * @return array
 *   The form.
 */
function _membership_entity_new_account_after_build($form, &$form_state) {
  if (isset($form['membership']['new_account']['fields'])
    && isset($form_state['input']['member_source']) && $form_state['input']['member_source'] != 'new') {
    _membership_entity_unset_required($form['membership']['new_account']['fields']);
  }
  return $form;
}

/**
 * After build: look for an account the new member may already have.
 *
 * Runs on the submitted form, once its values are known and before validation,
 * so that the "different person" checkbox can be shown alongside the warning
 * that needs it. The warning itself is raised in
 * _membership_entity_new_account_validate().
 *
 * @param array $form
 *   The built membership form.
 * @param array $form_state
 *   The form state; the accounts found are kept in
 *   $form_state['membership_entity_duplicates'].
 *
 * @return array
 *   The form.
 */
function _membership_entity_new_account_duplicates_after_build($form, &$form_state) {
  if (empty($form_state['process_input']) || !isset($form_state['values']['new_account'])
    || !_membership_entity_creating_account($form_state)) {
    return $form;
  }

  $duplicates = _membership_entity_possible_duplicates($form_state['values']['new_account']);
  $form_state['membership_entity_duplicates'] = $duplicates;
  if ($duplicates) {
    $element = &$form['membership']['new_account']['not_duplicate'];
    $element['#prefix'] = '<div class="membership-entity-not-duplicate messages warning">';
    // Who they are is only shown to someone who could choose the account
    // instead; anyone else is told only that there is one.
    if (user_access('administer memberships')) {
      $items = array();
      foreach ($duplicates as $account) {
        // The label is already escaped, and l() escapes again: undo the first.
        $text = html_entity_decode(strip_tags(_membership_entity_account_label($account)), ENT_QUOTES, 'UTF-8');
        $items[] = l($text, 'user/' . $account->uid, array('attributes' => array('target' => '_blank')));
      }
      $element['#description'] = t('Possibly the same person:') . theme('item_list', array('items' => $items))
        . t('If it is, choose "An existing user account" above and search for them instead.');
    }
    else {
      $element['#description'] = t('If it is the same person, ask the site administrator to add their existing account instead.');
    }
  }
  return $form;
}

/**
 * Clear #required on an element and everything inside it.
 *
 * @param array $element
 *   The element, altered in place.
 */
function _membership_entity_unset_required(array &$element) {
  $element['#required'] = FALSE;
  foreach (element_children($element) as $key) {
    _membership_entity_unset_required($element[$key]);
  }
}

/**
 * Submit handler: create the primary member's account before the membership.
 *
 * Runs ahead of membership_entity_edit_form_submit(), which needs a uid to hang
 * the membership on.
 *
 * @see membership_entity_edit_form()
 */
function membership_entity_create_member_account_submit($form, &$form_state) {
  if (!_membership_entity_creating_account($form_state)) {
    return;
  }

  $values = $form_state['values']['new_account'];

  // Backdrop's user_save() takes an entity; the Drupal 7 (NULL, $edit) form
  // does not exist. Roles are left alone deliberately - membership status is
  // what grants the member role, through the controller.
  $account = entity_create('user', array(
    'name' => $values['name'],
    'mail' => $values['mail'],
    'pass' => user_password(32),
    'init' => $values['mail'],
    'status' => 1,
  ));
  // Name, address and the rest, from the registration fields on the form.
  if (isset($form['membership']['new_account']['fields'])) {
    field_attach_submit('user', $account, $form['membership']['new_account']['fields'], $form_state);
  }
  $account->save();

  if (empty($account->uid)) {
    form_set_error('new_account][name', t('The account could not be created, so no membership was saved.'));
    $form_state['rebuild'] = TRUE;
    return;
  }

  $form_state['values']['uid'] = $account->uid;
  $form_state['membership_entity_new_account'] = $account;

  watchdog('membership_entity', 'Created account %name while adding a membership.', array(
    '%name' => $account->name,
  ), WATCHDOG_NOTICE, l(t('edit'), 'user/' . $account->uid . '/edit'));

  backdrop_set_message(t('Created an account for %name.', array('%name' => user_format_name($account))));
}

/**
 * Whether this submission is creating the primary member's account.
 *
 * @param array $form_state
 *   The current state of the form.
 *
 * @return bool
 *   TRUE when the new account branch is the one in use.
 */
function _membership_entity_creating_account($form_state) {
  if (!isset($form_state['values']['new_account'])) {
    return FALSE;
  }

  // Where no choice was offered the fields are the only way to name the member,
  // so their presence is the answer.
  return !isset($form_state['values']['member_source'])
    || $form_state['values']['member_source'] == 'new';
}

/**
 * Retained memberships held by a set of accounts.
 *
 * @param array $accounts
 *   User objects, keyed by uid.
 *
 * @return array
 *   Retained memberships, keyed by mid.
 */
function _membership_entity_retained_for_accounts(array $accounts) {
  $retained = array();

  foreach ($accounts as $account) {
    if (empty($account->uid)) {
      continue;
    }
    foreach (membership_entity_load_by_user($account->uid) as $membership) {
      if (membership_entity_is_retained($membership)) {
        $retained[$membership->mid] = $membership;
      }
    }
  }

  return $retained;
}

/**
 * Take the deleting options off an account cancellation form.
 *
 * Disabling the account is better than deleting it in every respect that
 * matters to a kept record: the address, the e-mail and any profile fields stay
 * where they are, so the membership still knows who it belonged to without
 * anything having to be copied out of the account first. It also leaves the
 * person able to be reinstated rather than re-created, which is what keeping
 * their member number on a rejoin depends on.
 *
 * @param array $form
 *   The cancellation form, altered in place.
 * @param array $retained
 *   The memberships that are being kept.
 * @param string $explanation
 *   Text saying which accounts are affected.
 */
function _membership_entity_restrict_cancel_methods(&$form, array $retained, $explanation) {
  foreach (array('user_cancel_reassign', 'user_cancel_delete') as $method) {
    if (isset($form['user_cancel_method'][$method])) {
      unset($form['user_cancel_method'][$method]);
    }
  }

  // Whatever the site default is, it may have been one of the two just removed,
  // which would leave nothing selected.
  if (isset($form['user_cancel_method']['user_cancel_block'])) {
    $form['user_cancel_method']['user_cancel_block']['#default_value'] = 'user_cancel_block';
  }

  $reasons = array();
  foreach ($retained as $membership) {
    $reasons[] = membership_entity_retention_reason($membership);
  }

  $form['membership_entity_retained'] = array(
    '#theme_wrappers' => array('container'),
    '#attributes' => array('class' => array('messages', 'warning')),
    '#markup' => $explanation . theme('item_list', array('items' => $reasons)),
    '#weight' => -10,
  );

  $form['#validate'][] = '_membership_entity_cancel_method_validate';
}

/**
 * Validate handler: refuse a cancellation method that deletes the account.
 *
 * The options are taken off the form, but a radio can be posted around, so the
 * rule is enforced here as well. Restricting what is offered is presentation;
 * this is the part that holds.
 */
function _membership_entity_cancel_method_validate($form, &$form_state) {
  if (!in_array($form_state['values']['user_cancel_method'], array('user_cancel_reassign', 'user_cancel_delete'))) {
    return;
  }

  form_set_error('user_cancel_method', t('These accounts hold membership records that are being kept, so they cannot be deleted. Disable the account instead — the record then keeps the address and contact details it was made with. An administrator with permission to delete retained memberships can remove the records first if they are genuinely to go.'));
}

/**
 * Implements hook_form_FORM_ID_alter() for user_cancel_confirm_form().
 *
 * Deleting an account would either destroy a membership record that is being
 * kept, or strand it with nobody to link to. Offer disabling the account
 * instead, which keeps everything the record needs.
 */
function membership_entity_form_user_cancel_confirm_form_alter(&$form, &$form_state) {
  if (empty($form['_account']['#value'])) {
    return;
  }

  $account = $form['_account']['#value'];
  $retained = _membership_entity_retained_for_accounts(array($account->uid => $account));
  if (empty($retained)) {
    return;
  }

  _membership_entity_restrict_cancel_methods($form, $retained, t('This account holds membership records that are being kept, so it cannot be deleted. Disabling it keeps the account details the records were made with, and the person can be reinstated later.'));
}

/**
 * Implements hook_form_FORM_ID_alter() for user_multiple_cancel_confirm().
 *
 * @see membership_entity_form_user_cancel_confirm_form_alter()
 */
function membership_entity_form_user_multiple_cancel_confirm_alter(&$form, &$form_state) {
  if (empty($form_state['accounts'])) {
    return;
  }

  $retained = _membership_entity_retained_for_accounts($form_state['accounts']);
  if (empty($retained)) {
    return;
  }

  _membership_entity_restrict_cancel_methods($form, $retained, format_plural(count($retained),
    'One of these accounts holds a membership record that is being kept, so none of them can be deleted in one go. Disabling them keeps the account details the records were made with.',
    'These accounts hold @count membership records that are being kept, so they cannot be deleted. Disabling them keeps the account details the records were made with.'));
}

/**
 * Validate the membership entity form.
 *
 * @see membership_entity_form()
 */
function membership_entity_form_validate($form, &$form_state) {
  $values = &$form_state['values'];
  $membership = $form['#membership_entity'];

  // A membership must belong to somebody. Where creating the account is on
  // offer the primary member field is not marked required, so whichever branch
  // was chosen has to be checked here instead.
  if (isset($form['membership']['new_account'])) {
    if (_membership_entity_creating_account($form_state)) {
      _membership_entity_new_account_validate($form, $form_state);
    }
    elseif (empty($values['uid'])) {
      form_set_error('uid', t('Choose the member this membership is for, or create an account for them.'));
    }
    // Someone limited to one membership may name only its own people, or
    // someone by exact e-mail address, and may not add a person who is
    // already beneath it or beneath another membership.
    elseif (!empty($form['#membership_entity_scoped_parent'])) {
      $parent = $form['#membership_entity_scoped_parent'];
      $typed = isset($form_state['input']['uid'][0]['value']) ? $form_state['input']['uid'][0]['value'] : '';
      $account = _membership_entity_scoped_resolve($parent, $typed);
      $uid = is_array($values['uid']) ? reset($values['uid']) : $values['uid'];
      if (!$account || $account->uid != $uid) {
        // The same words as an unknown username, so nothing is learnt about
        // accounts outside the membership.
        form_set_error('uid', t('Could not find an account with the username %name', array('%name' => $typed)));
      }
      elseif ($problem = _membership_entity_scoped_account_problem($parent, $account)) {
        form_set_error('uid', $problem);
      }
    }
  }

  // The joining date arrives as a Y-m-d string and has to be a timestamp by the
  // time the entity is built. core's html_date_validate() has already rejected
  // anything that is not a real date, during the same recursion that runs
  // before this handler.
  if (isset($values['created'])) {
    $entered = trim($values['created']);

    if ($entered === '') {
      form_set_value($form['membership']['created'], !empty($membership->created) ? $membership->created : REQUEST_TIME, $form_state);
    }
    else {
      // Built in the site's timezone rather than the server's, and with the
      // time of day the record already had. Two things depend on that: a date
      // near midnight would otherwise land on the wrong day, and a membership
      // saved for some unrelated reason would silently have its stored moment
      // moved to 00:00.
      $timezone = new DateTimeZone(backdrop_get_user_timezone());
      $date = DateTime::createFromFormat(DATE_FORMAT_DATE, $entered, $timezone);

      if ($date === FALSE) {
        form_set_error('created', t('%date is not a date this membership could have begun on.', array('%date' => $entered)));
      }
      else {
        $time = !empty($membership->created)
          ? explode(':', format_date($membership->created, 'custom', 'H:i:s'))
          : array(0, 0, 0);
        $date->setTime((int) $time[0], (int) $time[1], (int) $time[2]);

        form_set_value($form['membership']['created'], $date->getTimestamp(), $form_state);
      }
    }
  }

  if (!empty($values['member_id'])) {
    // The member id must be unique across every membership type.
    if ((bool) db_query_range('SELECT mid FROM {membership_entity} WHERE mid <> :mid AND member_id = :member_id', 0, 1, array(':mid' => $membership->mid, ':member_id' => $values['member_id']))->fetchField()) {
      form_set_error('member_id', t('@label %member_id is already in use.', array(
        '@label' => membership_entity_member_id_label(),
        '%member_id' => $values['member_id'],
      )));
    }
  }

  // Flatten the primary member field and make sure there is not already a
  // membership for this user.
  if (!empty($values['uid']) && $uid = reset($values['uid'])) {
    if ($uid != $membership->uid) {
      $mid = membership_entity_conflicting_membership($uid, $membership->type, !empty($membership->mid) ? $membership->mid : 0);

      if ($mid) {
        form_set_error('uid', t('A current membership already exists for %name. Did you want to <a href="!url">renew</a> it? This membership type does not allow one person to hold two at once.', array(
          '%name' => membership_entity_member_name(membership_entity_load($mid)),
          '!url' => url('membership/' . $mid . '/renew'),
        )));
      }
    }
    form_set_value($form['membership']['uid'], $uid, $form_state);
  }

  if (!empty($values['secondary_members'])) {
    // Make sure secondary members are unique.
    form_set_value($form['membership']['secondary_members'], array_values(array_unique($values['secondary_members'])), $form_state);

    // Don't allow the primary member as a secondary member.
    foreach ($values['secondary_members'] as $delta => $value) {
      if ($values['uid'] == $value) {
        form_set_error("secondary_members][$delta][value", t('%name is the primary member.', array(
          '%name' => user_format_name(user_load($values['uid'])),
        )));
      }
    }
  }

  // Validate custom fields.
  entity_form_field_validate('membership_entity', $form, $form_state);
}

/**
 * Validate handler for the join form registration.
 */
function membership_entity_user_join_register_validate($form, &$form_state) {
  _membership_entity_form_field_validate('user', $form['user'], $form_state);
}

/**
 * Submit handler for the join form registration.
 *
 * @see user_register_submit()
 */
function membership_entity_user_join_register_submit($form, &$form_state) {
  $values = &$form_state['values']['user'];

  // A postal member's random password is put into $values['pass'] by
  // membership_entity_postal during validation, so it arrives here like any
  // other.
  $pass = !config_get('system.core', 'user_email_verification') ? $pass = $values['pass'] : user_password();

  // Remove unneeded values.
  form_state_values_clean($form_state);

  $values['pass'] = $pass;
  $values['init'] = $values['mail'];

  $account = $form['#user'];
  _membership_entity_form_submit_build_entity('user', $account, $form['user'], $form_state);

  // Backdrop's user_save() takes a single argument and simply calls
  // $account->save(); the Drupal 7 $edit array has no equivalent and was being
  // discarded. Save the entity directly and judge the outcome by its status,
  // as core's user_register_submit() does.
  $status = $account->save();

  // Terminate if an error occurred while saving the account.
  if ($status != SAVED_NEW) {
    backdrop_set_message(t('Error saving user account.'), 'error');
    $form_state['redirect'] = '';
    return;
  }
  $form_state['user'] = $account;
  $form_state['values']['uid'] = $values['uid'] = $account->uid;

  watchdog('membership_entity', 'New user registration with membership: %name (%email).', array(
    '%name' => $values['name'],
    '%email' => $values['mail'],
  ), WATCHDOG_NOTICE, l(t('edit'), 'user/' . $account->uid . '/edit'));

  $account->password = $pass;
  // No e-mail verification required; log in user immediately.
  if (!config_get('system.core', 'user_email_verification') && $account->status) {
    _user_mail_notify('register_no_approval_required', $account);
    $form_state['uid'] = $account->uid;
    user_login_submit(array(), $form_state);
    backdrop_set_message(t('Registration successful. You are now logged in.'));
    $form_state['redirect'] = '';
  }
  // No administrator approval required.
  elseif ($account->status) {
    _user_mail_notify('register_no_approval_required', $account);
    backdrop_set_message(t('A welcome message with further instructions has been sent to your e-mail address.'));
    $form_state['redirect'] = '';
  }
  else {
    _user_mail_notify('register_pending_approval', $account);
    backdrop_set_message(t('Thank you for applying for an account. Your account is currently pending approval by the site administrator.<br />In the meantime, a welcome message with further instructions has been sent to your e-mail address.'));
    $form_state['redirect'] = '';
  }
}

/**
 * Submit the membership entity form.
 *
 * @see membership_entity_form()
 * @see membership_entity_form_validate()
 */
function membership_entity_edit_form_submit($form, &$form_state) {
  $membership = $form['#membership_entity'];

  // Remove extra stuff.
  form_state_values_clean($form_state);
  entity_form_submit_build_entity('membership_entity', $membership, $form, $form_state);
  $status = membership_entity_save($membership);

  // Add the saved membership object to $form_state for other modules.
  $form_state['membership_entity'] = $membership;

  $t_args = array('%member_id' => $membership->member_id);
  switch ($status) {
    case SAVED_NEW:
      if (user_access('administer memberships')) {
        backdrop_set_message(t('Membership %member_id has been created.', $t_args));
        $form_state['redirect'] = 'membership/' . $membership->mid;
      }
      elseif (user_is_logged_in()) {
        backdrop_set_message(t('Your membership has been created.'));
        $form_state['redirect'] = 'user';
      }
      break;

    case SAVED_UPDATED:
      backdrop_set_message(t('Membership %member_id has been updated.', $t_args));
      $form_state['redirect'] = 'membership/' . $membership->mid;
      break;
  }
}

/**
 * Submit handler to delete a membership.
 */
function membership_entity_edit_form_delete($form, &$form_state) {
  $destination = array();
  if (isset($_GET['destination'])) {
    $destination = backdrop_get_destination();
    unset($_GET['destination']);
  }
  $membership = $form['#membership_entity'];
  $form_state['redirect'] = array(
    'membership/' . $membership->mid . '/delete',
    array('query' => $destination),
  );
}

/**
 * Dispaly a confirmation page before delteing a membership.
 */
function membership_entity_delete_confirm($form, &$form_state, $membership) {
  // Deleting a membership that still has sub-members would strand them against
  // a parent that no longer exists, leaving their access governed by nothing.
  // They have to be moved or removed first — a decision only an administrator
  // can make.
  if ($children = membership_entity_child_count($membership->mid)) {
    backdrop_set_title(t('This membership cannot be deleted yet'));

    $form['blocked'] = array(
      '#theme_wrappers' => array('container'),
      '#markup' => format_plural($children,
        'Membership %member_id still has 1 sub-member. Move or delete that membership first.',
        'Membership %member_id still has @count sub-members. Move or delete those memberships first.',
        array('%member_id' => $membership->member_id)),
    );

    $form['actions'] = array('#type' => 'actions');
    $form['actions']['back'] = array(
      '#type' => 'link',
      '#title' => t('Back to the membership'),
      '#href' => 'membership/' . $membership->mid,
    );

    return $form;
  }

  // Membership records are commonly kept for a fixed period after they lapse,
  // and for an organisation running a block insurance scheme they are insurance
  // records. Removing one early is a deliberate act, not a tidy-up.
  if (membership_entity_is_retained($membership) && !user_access('delete retained memberships')) {
    backdrop_set_title(t('This membership cannot be deleted yet'));

    $form['blocked'] = array(
      '#theme_wrappers' => array('container'),
      '#markup' => membership_entity_retention_reason($membership) . ' '
        . t('The period is set on the <a href="!url">membership type</a>.', array(
          '!url' => url('admin/memberships/types/manage/' . $membership->type),
        )),
    );

    $form['actions'] = array('#type' => 'actions');
    $form['actions']['back'] = array(
      '#type' => 'link',
      '#title' => t('Back to the membership'),
      '#href' => 'membership/' . $membership->mid,
    );

    return $form;
  }

  $form_state['memberships'] = array(
    $membership->mid => $membership,
  );

  $form['membership'] = array(
    '#theme_wrappers' => array('container'),
    '#attributes' => array(),
    '#markup' => t('You are about to delete membership %member_id.', array(
      '%member_id' => $membership->member_id,
    )),
  );

  $form['#submit'][] = 'membership_entity_multiple_delete_confirm_submit';
  return confirm_form($form, t('Are you sure you want to delete this membership?'), 'membership/' . $membership->mid, t('This action cannot be undone.'), t('Delete'), t('Cancel'));
}

/**
 * Submit the memberships delete confirm form.
 */
function membership_entity_multiple_delete_confirm_submit($form, &$form_state) {
  $memberships = $form_state['memberships'];
  if ($form_state['values']['confirm']) {
    membership_entity_delete_multiple(array_keys($memberships));
    $count = count($memberships);
    backdrop_set_message(format_plural($count, 'Deleted 1 membership.', 'Deleted @count memberships.'));
  }
  $form_state['redirect'] = 'admin/memberships';
}

/**
 * The registration form's text fields, with their storage table and column.
 *
 * Only plain text fields are searched: a select or a number has nothing a
 * person would type into a search for somebody.
 *
 * @return array
 *   Arrays of 'label', 'table' and 'column', keyed by field name.
 */
function _membership_entity_searchable_user_fields() {
  $fields = array();
  foreach (_membership_entity_registration_fields() as $field_name => $label) {
    $field = field_info_field($field_name);
    if (!$field || !in_array($field['type'], array('text', 'text_long', 'text_with_summary', 'email'))
      || $field['storage']['type'] != 'field_sql_storage') {
      continue;
    }
    // array(table => array(property => column)); the first column is 'value'.
    $storage = $field['storage']['details']['sql'][FIELD_LOAD_CURRENT];
    $columns = reset($storage);
    $fields[$field_name] = array(
      'label' => $label,
      'table' => key($storage),
      'column' => reset($columns),
    );
  }
  return $fields;
}

/**
 * Find accounts whose username, e-mail address or a registration field
 * contains the text.
 *
 * @param string $string
 *   The text typed.
 * @param int $limit
 *   The most accounts to return.
 * @param array|null $within
 *   (optional) Only these uids may be returned. NULL for any account.
 *
 * @return array
 *   For each account found, keyed by uid: 'account', and 'matched', the label
 *   and value of the registration field that matched (empty where the name or
 *   e-mail address did).
 */
function _membership_entity_member_search($string, $limit = MEMBERSHIP_ENTITY_MEMBER_SEARCH_LIMIT, $within = NULL) {
  $string = trim($string);
  if ($string === '' || (is_array($within) && !$within)) {
    return array();
  }
  $like = '%' . db_like($string) . '%';

  // Each column is matched on its own: comparing columns of different tables
  // together fails where their collations differ.
  $matched = array();
  $query = db_select('users', 'u')->fields('u', array('uid'))->condition('u.uid', 0, '>')
    ->condition(db_or()->condition('u.name', $like, 'LIKE')->condition('u.mail', $like, 'LIKE'))
    ->orderBy('u.name')->range(0, $limit);
  if (is_array($within)) {
    $query->condition('u.uid', $within, 'IN');
  }
  foreach ($query->execute()->fetchCol() as $uid) {
    $matched[$uid] = '';
  }

  foreach (_membership_entity_searchable_user_fields() as $info) {
    if (count($matched) >= $limit) {
      break;
    }
    $rows = db_select($info['table'], 'f')
      ->fields('f', array('entity_id', $info['column']))
      ->condition('f.entity_type', 'user')
      ->condition('f.' . $info['column'], $like, 'LIKE')
      ->range(0, $limit);
    if (is_array($within)) {
      $rows->condition('f.entity_id', $within, 'IN');
    }
    $rows = $rows->execute();
    foreach ($rows as $row) {
      if (!isset($matched[$row->entity_id])) {
        $matched[$row->entity_id] = $info['label'] . ': ' . $row->{$info['column']};
      }
    }
  }

  $results = array();
  foreach (user_load_multiple(array_slice(array_keys($matched), 0, $limit)) as $uid => $account) {
    $results[$uid] = array('account' => $account, 'matched' => $matched[$uid]);
  }
  return $results;
}

/**
 * Describe the memberships an account already holds, briefly.
 *
 * @param int $uid
 *   The account.
 *
 * @return array
 *   Plain text phrases, eg "member 00097", "sub-member of 00051".
 */
function _membership_entity_account_memberships($uid) {
  $phrases = array();
  $rows = db_query('SELECT me.member_id, me.status, p.member_id AS parent_id FROM {membership_entity} me LEFT JOIN {membership_entity} p ON p.mid = me.pid WHERE me.uid = :uid ORDER BY me.mid', array(':uid' => $uid));
  $statuses = membership_entity_get_status_list();
  foreach ($rows as $row) {
    $phrase = $row->parent_id
      ? t('sub-member @id of @parent', array('@id' => $row->member_id, '@parent' => $row->parent_id))
      : t('member @id', array('@id' => $row->member_id));
    if ($row->status != MEMBERSHIP_ENTITY_ACTIVE && isset($statuses[$row->status])) {
      $phrase .= ' (' . backdrop_strtolower($statuses[$row->status]) . ')';
    }
    $phrases[] = $phrase;
  }
  return $phrases;
}

/**
 * The account's e-mail address as shown to an administrator.
 *
 * @param User $account
 *   The account.
 *
 * @return string
 *   The address, or a note that the member has none.
 */
function _membership_entity_account_mail_text($account) {
  if (module_exists('membership_entity_postal') && membership_entity_postal_is_postal_account($account)) {
    return t('no e-mail address (postal member)');
  }
  return (string) $account->mail;
}

/**
 * Menu callback: suggestions for the existing-account search.
 *
 * Each suggestion shows enough to tell two people of the same name apart: the
 * name, the e-mail address, the field that matched where it was not either of
 * those, and any membership the account already holds. Its value is the
 * username, which is what the member select resolves.
 *
 * @param string $string
 *   The text typed.
 *
 * @return array
 *   Suggestion HTML keyed by username, for backdrop_json_deliver().
 */
function membership_entity_member_autocomplete($string = '') {
  return _membership_entity_member_autocomplete_matches($string);
}

/**
 * How many accounts a search would find, without the limit.
 *
 * @param string $string
 *   The text typed.
 * @param array|null $within
 *   (optional) Only these uids count. NULL for any account.
 *
 * @return int
 *   The number of distinct accounts matching.
 */
function _membership_entity_member_search_count($string, $within = NULL) {
  $string = trim($string);
  if ($string === '' || (is_array($within) && !$within)) {
    return 0;
  }
  $like = '%' . db_like($string) . '%';

  // Separate queries, for the same collation reason as the search itself.
  $query = db_select('users', 'u')->fields('u', array('uid'))->condition('u.uid', 0, '>')
    ->condition(db_or()->condition('u.name', $like, 'LIKE')->condition('u.mail', $like, 'LIKE'));
  if (is_array($within)) {
    $query->condition('u.uid', $within, 'IN');
  }
  $uids = array_flip($query->execute()->fetchCol());

  foreach (_membership_entity_searchable_user_fields() as $info) {
    $rows = db_select($info['table'], 'f')
      ->fields('f', array('entity_id'))
      ->condition('f.entity_type', 'user')
      ->condition('f.' . $info['column'], $like, 'LIKE');
    if (is_array($within)) {
      $rows->condition('f.entity_id', $within, 'IN');
    }
    $uids += array_flip($rows->execute()->fetchCol());
  }
  return count($uids);
}

/**
 * Build autocomplete suggestions, saying so when some were left out.
 *
 * Where more accounts match than are listed, a first line says how many were
 * found and how to narrow it. Core's autocomplete makes every line pickable,
 * so that line's value is what was typed: picking it changes nothing.
 *
 * @param string $string
 *   The text typed.
 * @param array|null $within
 *   (optional) Only these uids may be listed. NULL for any account.
 *
 * @return array
 *   Suggestion HTML keyed by the value each puts in the field.
 */
function _membership_entity_member_autocomplete_matches($string, $within = NULL) {
  $limit = MEMBERSHIP_ENTITY_MEMBER_SEARCH_LIMIT;
  $results = _membership_entity_member_search($string, $limit, $within);

  $matches = array();
  if (count($results) >= $limit && ($total = _membership_entity_member_search_count($string, $within)) > $limit) {
    // A trailing space keeps this key apart from any username, and is trimmed
    // away again before the value is used.
    $matches[trim($string) . ' '] = '<div class="membership-entity-search-more"><strong>'
      . t('Found @total — only showing the first @limit.', array('@total' => $total, '@limit' => $limit))
      . '</strong><br /><small>'
      . t('Type more of a name, e-mail address or postcode to narrow it down.')
      . '</small></div>';
  }
  foreach ($results as $result) {
    $matches[$result['account']->name] = _membership_entity_account_label($result['account'], $result['matched']);
  }
  return $matches;
}

/**
 * One line identifying an account to an administrator.
 *
 * @param User $account
 *   The account.
 * @param string $matched
 *   (optional) "Label: value" of a field worth showing, such as the one a
 *   search matched.
 *
 * @return string
 *   HTML: name, e-mail address, the extra field, and any memberships held.
 */
function _membership_entity_account_label($account, $matched = '') {
  $parts = array(user_format_name($account));
  if (user_format_name($account) != $account->name) {
    $parts[0] .= ' (' . $account->name . ')';
  }
  $parts[] = _membership_entity_account_mail_text($account);
  if ($matched !== '') {
    $parts[] = $matched;
  }
  $label = check_plain(implode(' — ', $parts));
  if ($memberships = _membership_entity_account_memberships($account->uid)) {
    $label .= ' <em>[' . check_plain(implode(', ', $memberships)) . ']</em>';
  }
  return $label;
}

/**
 * Accounts that may belong to the person whose account is about to be made.
 *
 * Compared on the fields the username pattern is built from (typically first
 * and last name), all of which must match, ignoring case. Without a pattern
 * naming fields there is nothing reliable to compare, and nothing is reported.
 * A clash of e-mail address is refused outright elsewhere.
 *
 * @param array $values
 *   The submitted new_account values.
 *
 * @return array
 *   Matching accounts keyed by uid, at most ten.
 */
function _membership_entity_possible_duplicates(array $values) {
  $pattern = (string) config_get('membership_entity.settings', 'new_account_username');
  if (!preg_match_all('/\[user:(field_[a-z0-9_]+)\]/', $pattern, $tokens)) {
    return array();
  }

  $fields = _membership_entity_searchable_user_fields();
  $query = db_select('users', 'u')->fields('u', array('uid'))->condition('u.uid', 0, '>')->range(0, 10);
  foreach (array_unique($tokens[1]) as $i => $field_name) {
    $items = isset($values['fields'][$field_name]) && is_array($values['fields'][$field_name]) ? reset($values['fields'][$field_name]) : NULL;
    $value = isset($items[0]['value']) ? trim($items[0]['value']) : '';
    // Every field of the pattern has to be filled in for a comparison to mean
    // anything, and has to be one we can search.
    if ($value === '' || !isset($fields[$field_name])) {
      return array();
    }
    $alias = 'f' . $i;
    $query->join($fields[$field_name]['table'], $alias, "$alias.entity_id = u.uid AND $alias.entity_type = 'user'");
    $query->where("LOWER($alias." . $fields[$field_name]['column'] . ') = LOWER(:v' . $i . ')', array(':v' . $i => $value));
  }

  $uids = $query->execute()->fetchCol();
  return $uids ? user_load_multiple($uids) : array();
}

/**
 * A summary of an account, for checking the right person has been chosen.
 *
 * @param User $account
 *   The account.
 *
 * @return string
 *   HTML.
 */
function membership_entity_member_summary($account) {
  $build = array(
    '#type' => 'container',
    '#attributes' => array('class' => array('membership-entity-member-summary')),
  );
  // Explicit weights: rendered fields carry their display weights, which would
  // otherwise sort them after the link.
  $build['name'] = array(
    '#markup' => '<p><strong>' . check_plain(user_format_name($account)) . '</strong> — ' . check_plain(_membership_entity_account_mail_text($account)) . '</p>',
    '#weight' => -1000,
  );
  $weight = 0;
  foreach (array_keys(_membership_entity_registration_fields()) as $field_name) {
    $build[$field_name] = field_view_field('user', $account, $field_name, array('label' => 'inline'));
    $build[$field_name]['#weight'] = $weight++;
  }
  if ($memberships = _membership_entity_account_memberships($account->uid)) {
    $build['memberships'] = array(
      '#markup' => '<p>' . t('Already holds: @list', array('@list' => implode(', ', $memberships))) . '</p>',
      '#weight' => 900,
    );
  }
  $build['edit'] = array(
    '#access' => user_access('administer users'),
    '#weight' => 1000,
    '#type' => 'link',
    '#title' => t('Edit account'),
    '#href' => 'user/' . $account->uid . '/edit',
    '#attributes' => array('target' => '_blank', 'rel' => 'noopener'),
    '#suffix' => ' ' . t('(opens in a new tab)'),
  );
  return backdrop_render($build);
}

/**
 * Menu callback: the summary of the account named in ?name=, as JSON.
 *
 * @return array
 *   'html', empty where no account has that name.
 */
function membership_entity_member_summary_page() {
  $name = isset($_GET['name']) ? trim((string) $_GET['name']) : '';
  $account = $name !== '' ? user_load_by_name($name) : FALSE;
  if (!$account && valid_email_address($name)) {
    $account = user_load_by_mail($name);
  }
  return array('html' => $account ? membership_entity_member_summary($account) : '');
}

/**
 * The accounts holding memberships beneath a given membership, at any status.
 *
 * @param int $pid
 *   The parent membership id.
 *
 * @return array
 *   User ids.
 */
function _membership_entity_scoped_uids($pid) {
  // Only members the current user may view. Being allowed to add members does
  // not by itself mean being allowed to read the existing members' details,
  // which the search and its summary show.
  $mids = db_query('SELECT mid FROM {membership_entity} WHERE pid = :pid AND uid > 0', array(':pid' => $pid))->fetchCol();
  $uids = array();
  foreach (membership_entity_load_multiple($mids) as $membership) {
    if (membership_entity_access('view', $membership)) {
      $uids[$membership->uid] = $membership->uid;
    }
  }
  return array_values($uids);
}

/**
 * Find the account a scoped search names: one of the membership's own people
 * by username, or anyone by their exact e-mail address.
 *
 * Nothing else resolves, so somebody limited to one membership cannot test
 * whether a username exists elsewhere; an e-mail address they already know is
 * the only way to reach an account outside it.
 *
 * @param MembershipEntity $parent
 *   The membership members are being added to.
 * @param string $value
 *   A username or an e-mail address.
 *
 * @return User|false
 *   The account, or FALSE.
 */
function _membership_entity_scoped_resolve(MembershipEntity $parent, $value) {
  $value = trim((string) $value);
  if ($value === '') {
    return FALSE;
  }
  if (valid_email_address($value) && ($account = user_load_by_mail($value))) {
    return $account;
  }
  $account = user_load_by_name($value);
  return ($account && in_array($account->uid, _membership_entity_scoped_uids($parent->mid))) ? $account : FALSE;
}

/**
 * Menu callback: suggestions from one membership's own people.
 *
 * @param MembershipEntity $parent
 *   The membership members are being added to.
 * @param string $string
 *   The text typed.
 *
 * @return array
 *   Suggestion HTML keyed by username.
 */
function membership_entity_scoped_member_autocomplete(MembershipEntity $parent, $string = '') {
  if (user_access('administer memberships')) {
    return membership_entity_member_autocomplete($string);
  }
  return _membership_entity_member_autocomplete_matches($string, _membership_entity_scoped_uids($parent->mid));
}

/**
 * Menu callback: the summary for a scoped search, as JSON.
 *
 * One of the membership's own people gets the full summary. Someone found by
 * e-mail address from outside it is shown by name only, with whether they can
 * be added here; their address and other details stay private.
 *
 * @param MembershipEntity $parent
 *   The membership members are being added to.
 *
 * @return array
 *   'html'.
 */
function membership_entity_scoped_member_summary_page(MembershipEntity $parent) {
  if (user_access('administer memberships')) {
    return membership_entity_member_summary_page();
  }
  $value = isset($_GET['name']) ? $_GET['name'] : '';
  $account = _membership_entity_scoped_resolve($parent, $value);
  if (!$account) {
    return array('html' => '');
  }
  if (in_array($account->uid, _membership_entity_scoped_uids($parent->mid))) {
    return array('html' => membership_entity_member_summary($account));
  }
  $html = '<div class="membership-entity-member-summary"><p><strong>' . check_plain(user_format_name($account)) . '</strong> — ' . t('has an account.') . '</p>';
  if ($problem = _membership_entity_scoped_account_problem($parent, $account)) {
    $html .= '<p>' . $problem . '</p>';
  }
  return array('html' => $html . '</div>');
}

/**
 * Why an account cannot be added beneath a membership by someone limited to it.
 *
 * Someone already beneath it is renewed, not added again. Someone beneath a
 * different membership is a matter for the site administrator, who decides
 * whether a person may belong to two.
 *
 * @param MembershipEntity $parent
 *   The membership members are being added to.
 * @param User $account
 *   The account chosen.
 *
 * @return string
 *   The reason, as HTML, or '' if it may be added.
 */
function _membership_entity_scoped_account_problem(MembershipEntity $parent, $account) {
  $rows = db_query('SELECT member_id, pid FROM {membership_entity} WHERE uid = :uid AND pid > 0', array(':uid' => $account->uid))->fetchAll();
  foreach ($rows as $row) {
    if ($row->pid == $parent->mid) {
      $renewals = 'membership/' . $parent->mid . '/renewals';
      return t('%name is already a member here (%id). To bring them back, renew them rather than adding them again.', array(
        '%name' => user_format_name($account),
        '%id' => $row->member_id,
      )) . (backdrop_valid_path($renewals) ? ' ' . l(t('Go to Renewals'), $renewals) : '');
    }
  }
  if ($rows) {
    return t('%name already belongs to another membership. Ask the site administrator to add them here.', array(
      '%name' => user_format_name($account),
    ));
  }
  return '';
}
