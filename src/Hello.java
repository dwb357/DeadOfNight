//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

class Hello {
	public static void main(Mobile mob, String argv[]) {
		int		i;

		mob.Send("Keywords: " + mob.Keywords() + "\n");
		mob.Send("Name: " + mob.Name() + "\n");
		mob.Send("Title: " + mob.Title() + "\n");
		mob.Send("LongName: " + mob.LongName() + "\n");
		if(mob.Description() != null)
			mob.Send("Description: " + mob.Description() + "\n");
		else
			mob.Send("Description: <NONE>\n");
	}
}
