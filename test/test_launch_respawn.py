#!/usr/bin/env python3
"""Static regression test: launch files must expose respawn options.

Checks that the camera and pan-tilt nodes declare respawn/respawn_delay
launch arguments (so a crash restarts the node) and that full_system
forwards them into both included launches. stdlib only, no ROS needed:

    python3 test_launch_respawn.py
"""
import ast
import pathlib
import sys

SRC = pathlib.Path(__file__).resolve().parents[1].parent
SERVO_LAUNCH = SRC / 'servo_motor_ros2' / 'launch' / 'pan_tilt_servo.launch.py'
CAMERA_LAUNCH = SRC / 'camera_pub_cpp_ros2' / 'launch' / 'camera_launch.py'
FULL_SYSTEM = SRC / 'servo_motor_ros2' / 'launch' / 'full_system.launch.py'

failures = []


def check(cond, msg):
    if not cond:
        failures.append(msg)


def declared_defaults(tree):
    """Map DeclareLaunchArgument name -> default string."""
    out = {}
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and getattr(node.func, 'id', '') == 'DeclareLaunchArgument':
            if node.args and isinstance(node.args[0], ast.Constant):
                default = None
                for kw in node.keywords:
                    if kw.arg == 'default_value' and isinstance(kw.value, ast.Constant):
                        default = kw.value.value
                out[node.args[0].value] = default
    return out


def node_respawn_kwargs(tree):
    """Map respawn kwarg name -> source of its value for Node(...) calls."""
    out = {}
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and getattr(node.func, 'id', '') == 'Node':
            for kw in node.keywords:
                if kw.arg in ('respawn', 'respawn_delay'):
                    out[kw.arg] = ast.dump(kw.value)
    return out


def include_forwardings(tree):
    """List launch_arguments dicts of IncludeLaunchDescription calls as {key: LaunchConfiguration target}."""
    forwards = []
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and getattr(node.func, 'id', '') == 'IncludeLaunchDescription':
            for kw in node.keywords:
                if kw.arg != 'launch_arguments' or not isinstance(kw.value, ast.Call):
                    continue
                func = kw.value.func
                if not (isinstance(func, ast.Attribute) and func.attr == 'items'):
                    continue
                mapping = {}
                if isinstance(func.value, ast.Dict):
                    for k, v in zip(func.value.keys, func.value.values):
                        if isinstance(k, ast.Constant) and isinstance(v, ast.Call):
                            if getattr(v.func, 'id', '') == 'LaunchConfiguration' and v.args:
                                if isinstance(v.args[0], ast.Constant):
                                    mapping[k.value] = v.args[0].value
                if mapping:
                    forwards.append(mapping)
    return forwards


def check_node_launch(path, delay_default):
    tree = ast.parse(path.read_text(), filename=str(path))
    defaults = declared_defaults(tree)
    check(defaults.get('respawn') == 'true', f'{path.name}: respawn arg must default to true')
    check(defaults.get('respawn_delay') == delay_default,
          f'{path.name}: respawn_delay arg must default to {delay_default}')
    kwargs = node_respawn_kwargs(tree)
    check('LaunchConfiguration' in kwargs.get('respawn', '') and "'respawn'" in kwargs.get('respawn', ''),
          f'{path.name}: Node respawn must use LaunchConfiguration(respawn)')
    check('LaunchConfiguration' in kwargs.get('respawn_delay', ''),
          f'{path.name}: Node respawn_delay must use LaunchConfiguration(respawn_delay)')


check_node_launch(SERVO_LAUNCH, '2.0')
check_node_launch(CAMERA_LAUNCH, '1.0')

full_tree = ast.parse(FULL_SYSTEM.read_text(), filename=str(FULL_SYSTEM))
full_defaults = declared_defaults(full_tree)
for arg in ('camera_respawn', 'camera_respawn_delay', 'servo_respawn', 'servo_respawn_delay'):
    check(arg in full_defaults, f'full_system.launch.py: missing DeclareLaunchArgument({arg})')

forwards = include_forwardings(full_tree)
check({'respawn': 'camera_respawn', 'respawn_delay': 'camera_respawn_delay'} in forwards,
      'full_system.launch.py: camera include must forward respawn/respawn_delay')
check({'respawn': 'servo_respawn', 'respawn_delay': 'servo_respawn_delay'} in forwards,
      'full_system.launch.py: servo include must forward respawn/respawn_delay')

if failures:
    print('FAIL:')
    for msg in failures:
        print(f'  - {msg}')
    sys.exit(1)
print('OK: respawn options present in camera, servo, and full_system launches')
