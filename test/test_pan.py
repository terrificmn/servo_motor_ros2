#!/usr/bin/env python3
"""
Quick manual test client for the /pan_tilt action.
Run alongside the action server to poke it without the browser.

Usage:
    python3 test_pan_tilt.py 0.5 0.0     # pan right at half speed
    python3 test_pan_tilt.py -0.5 0.0    # pan left
    python3 test_pan_tilt.py 0.0 0.0     # hold (still exercises the watchdog)
"""
import sys
import rclpy
from rclpy.node import Node
from rclpy.action import ActionClient
from pan_tilt_interfaces.action import PanTilt


class PanTiltTestClient(Node):
    def __init__(self):
        super().__init__('pan_tilt_test_client')
        self._client = ActionClient(self, PanTilt, 'pan_tilt')

    def send(self, pan_speed, tilt_speed):
        self._client.wait_for_server()
        goal = PanTilt.Goal()
        goal.pan_speed = pan_speed
        goal.tilt_speed = tilt_speed

        send_future = self._client.send_goal_async(goal, feedback_callback=self.on_feedback)
        rclpy.spin_until_future_complete(self, send_future)
        goal_handle = send_future.result()

        if not goal_handle.accepted:
            self.get_logger().info('Goal rejected')
            return

        result_future = goal_handle.get_result_async()
        rclpy.spin_until_future_complete(self, result_future)
        result = result_future.result().result
        self.get_logger().info(
            f'Done: pan={result.final_pan_angle:.1f} '
            f'tilt={result.final_tilt_angle:.1f} reason={result.stop_reason}'
        )

    def on_feedback(self, feedback_msg):
        fb = feedback_msg.feedback
        self.get_logger().info(f'  feedback: pan={fb.current_pan_angle:.1f} tilt={fb.current_tilt_angle:.1f}')


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(1)

    pan_speed = float(sys.argv[1])
    tilt_speed = float(sys.argv[2])

    rclpy.init()
    client = PanTiltTestClient()
    client.send(pan_speed, tilt_speed)
    client.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()