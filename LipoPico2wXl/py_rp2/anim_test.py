from time import ticks_ms
import fxfcns
import altra
from altra import types as tp
from start_xserv import xs


def create_canvas():
  my_canvas = altra.canvas(xs, 0)

  ship_sprite = fxfcns.create_sprite_32()
  ship_sprite.set_pos(tp.point(200, 80))
  ship_sprite.set_z_coord(5)
  ship_sprite.set_collis_group(2)
  my_canvas.add_sprite(ship_sprite)

  bullet_sprite = fxfcns.create_sprite_bullet()
  bullet_sprite.set_pos(tp.point(187, 0))
  bullet_sprite.set_z_coord(2)
  bullet_sprite.set_collis_group(2)
  my_canvas.add_sprite(bullet_sprite)

  my_background = fxfcns.create_background()
  my_canvas.add_sprite(my_background)

  my_canvas.enable_aabb = True
  my_canvas.enable_ent = True
  my_canvas.enable_sta = False
  my_canvas.enable_pixelwise = False

  return my_canvas


def test_anim():
  my_canvas = create_canvas()
  anim_next_frame = 0

  bullet = my_canvas.get_content()[1]
  bullet_name = bullet.get_name()
  ship = my_canvas.get_content()[2]
  ship_name = ship.get_name()

  bkg_name = my_canvas.get_content()[0].get_name()

  print(f"bullet_id: {bullet_name} / ship_id: {ship_name} / bkg_id: {bkg_name}")

  for i in range(120):
    bullet.move(0, 3)

    if not my_canvas.cycle(1000):
      print("Timed out waiting for display transfer.")
      break

    # aabb_collisions = my_canvas.get_aabb_collisions()
    ent_collisions = my_canvas.get_ent_collisions()
    # sta_collisions = my_canvas.get_sta_collisions()
    # pix_collisions = my_canvas.get_pixelwise_collisions()

    if my_canvas.have_collided(bullet, ship, ent_collisions):
      print("collision detected")
      ship.set_anim_active(True)
        

    if ship.get_anim_active():
        if ticks_ms() >= anim_next_frame:
          print(f"inc_fx_idx {ticks_ms()} / {anim_next_frame}")   
          ship.inc_fx_idx()
          anim_next_frame = ticks_ms() + 200
        if ship.get_fx_idx() >= 5:
            ship.set_anim_active(False)
            ship.set_visible(False)


def run():
  xs.switch_mode(xs.XMODE_GFXP)
  test_anim()
  xs.switch_mode(xs.XMODE_TEXT)


run()

