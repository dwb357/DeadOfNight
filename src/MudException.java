//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

import java.lang.String;

//
// A generic exception thrown by the mud java system
//
class MudException extends java.lang.Exception {
	public MudException(String error) {
		super(error);
	}
}
